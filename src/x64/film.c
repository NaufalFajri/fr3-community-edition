/* The films of the 64-bit Windows version, decoded and played by DirectShow with Windows' own decoders. (The 32-bit version uses the game's getkey.dll.)
   Interface in x64.h, used by playmov.c. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <dshow.h>
#include <dshowasf.h>
#pragma comment(lib, "strmiids.lib")

/* no longer in the Windows SDK */
typedef struct ISampleGrabber ISampleGrabber;

struct ISampleGrabber
{
	const struct
	{
		HRESULT (WINAPI *QueryInterface)(ISampleGrabber *self, REFIID iid, void **object);
		ULONG (WINAPI *AddRef)(ISampleGrabber *self);
		ULONG (WINAPI *Release)(ISampleGrabber *self);
		HRESULT (WINAPI *SetOneShot)(ISampleGrabber *self, BOOL one_shot);
		HRESULT (WINAPI *SetMediaType)(ISampleGrabber *self, const AM_MEDIA_TYPE *type);
		HRESULT (WINAPI *GetConnectedMediaType)(ISampleGrabber *self, AM_MEDIA_TYPE *type);
		HRESULT (WINAPI *SetBufferSamples)(ISampleGrabber *self, BOOL buffer);
		HRESULT (WINAPI *GetCurrentBuffer)(ISampleGrabber *self, long *size, long *buffer);
	} *lpVtbl;
};

static const GUID sample_grabber_class = {0xc1f400a0, 0x3f08, 0x11d3, {0x9f, 0x0b, 0x00, 0x60, 0x08, 0x03, 0x9e, 0x37}};
static const GUID null_renderer_class = {0xc1f400a4, 0x3f08, 0x11d3, {0x9f, 0x0b, 0x00, 0x60, 0x08, 0x03, 0x9e, 0x37}};
static const GUID sample_grabber_interface = {0x6b652fff, 0x11fe, 0x4fce, {0x92, 0xad, 0x02, 0x66, 0xb5, 0xd7, 0xc7, 0x8f}};

static IGraphBuilder *graph;
static IMediaControl *control;
static IMediaEvent *events;
static IBasicAudio *audio;
static ISampleGrabber *grabber;
static long *picture;
static long picture_size;
static int row_size;
static int rows;

#define RELEASE(object) if (object) { (object)->lpVtbl->Release(object); (object) = NULL; }

static IBaseFilter *add_filter(const GUID *class_id)
{
	IBaseFilter *filter = NULL;

	if (SUCCEEDED(CoCreateInstance(class_id, NULL, CLSCTX_INPROC_SERVER, &IID_IBaseFilter, (void **)&filter)))
		IGraphBuilder_AddFilter(graph, filter, NULL);
	return filter;
}

/* The filter's first free pin of this direction, for this kind of data if type isn't NULL. */
static IPin *find_pin(IBaseFilter *filter, PIN_DIRECTION wanted, const GUID *type)
{
	IEnumPins *pins;
	IPin *pin;

	if (!filter || FAILED(IBaseFilter_EnumPins(filter, &pins)))
		return NULL;

	while (IEnumPins_Next(pins, 1, &pin, NULL) == S_OK)
	{
		PIN_DIRECTION direction;
		IEnumMediaTypes *types;
		AM_MEDIA_TYPE *offered;
		int found = 0;

		IPin_QueryDirection(pin, &direction);
		if (direction == wanted && !type)
			found = 1;
		else if (direction == wanted && SUCCEEDED(IPin_EnumMediaTypes(pin, &types)))
		{
			if (IEnumMediaTypes_Next(types, 1, &offered, NULL) == S_OK)
			{
				found = IsEqualGUID(&offered->majortype, type);
				CoTaskMemFree(offered->pbFormat);
				CoTaskMemFree(offered);
			}
			IEnumMediaTypes_Release(types);
		}
		if (found)
		{
			IEnumPins_Release(pins);
			return pin;
		}
		IPin_Release(pin);
	}

	IEnumPins_Release(pins);
	return NULL;
}

static int connect(IPin *output, IPin *input)
{
	int connected = output && input && SUCCEEDED(IGraphBuilder_Connect(graph, output, input));

	RELEASE(output)
	RELEASE(input)
	return connected;
}

void film_close(void)
{
	if (!graph)
		return;
	if (control)
		IMediaControl_Stop(control);
	RELEASE(control)
	RELEASE(events)
	RELEASE(audio)
	RELEASE(grabber)
	RELEASE(graph)
	free(picture);
	picture = NULL;
	CoUninitialize();
}

int film_open(const char *filename, int sound, int *width, int *height)
{
	IBaseFilter *source, *grabber_filter, *renderer;
	IFileSourceFilter *file = NULL;
	AM_MEDIA_TYPE type = {0};
	WCHAR path[MAX_PATH];
	int opened = 0;

	film_close();
	MultiByteToWideChar(CP_ACP, 0, filename, -1, path, MAX_PATH);
	CoInitialize(NULL);
	if (FAILED(CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, &IID_IGraphBuilder, (void **)&graph)))
	{
		CoUninitialize();
		return 0;
	}
	source = add_filter(&CLSID_WMAsfReader);
	grabber_filter = add_filter(&sample_grabber_class);
	renderer = add_filter(&null_renderer_class);
	if (source && grabber_filter && renderer
		&& SUCCEEDED(IBaseFilter_QueryInterface(grabber_filter, &sample_grabber_interface, (void **)&grabber))
		&& SUCCEEDED(IBaseFilter_QueryInterface(source, &IID_IFileSourceFilter, (void **)&file))
		&& SUCCEEDED(IFileSourceFilter_Load(file, path, NULL)))
	{
		type.majortype = MEDIATYPE_Video;
		type.subtype = MEDIASUBTYPE_RGB32;
		type.formattype = FORMAT_VideoInfo;
		grabber->lpVtbl->SetMediaType(grabber, &type);
		if (connect(find_pin(source, PINDIR_OUTPUT, &MEDIATYPE_Video), find_pin(grabber_filter, PINDIR_INPUT, NULL))
			&& connect(find_pin(grabber_filter, PINDIR_OUTPUT, NULL), find_pin(renderer, PINDIR_INPUT, NULL))
			&& SUCCEEDED(grabber->lpVtbl->GetConnectedMediaType(grabber, &type)))
		{
			const BITMAPINFOHEADER *header = &((VIDEOINFOHEADER *)type.pbFormat)->bmiHeader;
			IPin *pin = sound ? find_pin(source, PINDIR_OUTPUT, &MEDIATYPE_Audio) : NULL;

			*width = header->biWidth;
			*height = rows = abs(header->biHeight);
			row_size = header->biWidth * 4;
			picture_size = row_size * rows;
			picture = calloc(1, picture_size);
			CoTaskMemFree(type.pbFormat);
			if (pin)
			{
				IGraphBuilder_Render(graph, pin);		/* without a sound card the film is silent */
				IPin_Release(pin);
			}
			grabber->lpVtbl->SetBufferSamples(grabber, TRUE);
			IGraphBuilder_QueryInterface(graph, &IID_IMediaControl, (void **)&control);
			IGraphBuilder_QueryInterface(graph, &IID_IMediaEvent, (void **)&events);
			IGraphBuilder_QueryInterface(graph, &IID_IBasicAudio, (void **)&audio);
			opened = control && events && SUCCEEDED(IMediaControl_Run(control));
		}
	}
	RELEASE(file)
	RELEASE(source)
	RELEASE(grabber_filter)
	RELEASE(renderer)
	if (!opened)
		film_close();
	return opened;
}

/* Copies the newest picture to data, bottom row first. Returns 0 when the film is over. */
int film_update(unsigned char *data, int pitch)
{
	long event;
	long size = picture_size;
	int row;

	if (!graph || IMediaEvent_WaitForCompletion(events, 0, &event) == S_OK)
		return 0;
	grabber->lpVtbl->GetCurrentBuffer(grabber, &size, picture);		/* before the first picture it fails and the film is black */

	for (row = 0; row < rows; row++)
		memcpy(data + row * pitch, (char *)picture + row * row_size, row_size);

	return 1;
}

void film_set_volume(int volume)
{
	if (audio)
		IBasicAudio_put_Volume(audio, volume);
}
