/* DirectSound 8 as soundsys.c uses it, the streams of a_stream.c (the speech, there played by DirectMusic) and the music of wma.c (there DirectShow), on
   SDL 3 and FFmpeg's WMA decoder: everything is mixed here into one stream. No 3D buffers, soundsys.c then works out the volumes itself. No effects: the game never switches them on. */
#include <math.h>
#include <dsound.h>
#include <soundsys.h>
#include <a_stream.h>
#include <wma.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include "platform.h"

#define OK 0
#define FAILED (-1)
#define RATE 48000
#define BLOCK 512

typedef struct VOICE
{
	const IDirectSoundBuffer8Vtbl *vtbl;
	struct VOICE *next;
	WAVEFORMATEX format;
	DWORD flags;
	short *data;
	int size;			/* in bytes */
	double position;		/* in frames */
	double step;
	float volume, pan;		/* in hundredths of a decibel */
	float left, right;		/* as they are now: a change takes one block, so that it doesn't click */
	char playing, looping, started;
} VOICE;

struct AUDIO_STREAM_SEGMENT_STRUCT
{
	short *data;
	int size;
	SDL_AudioSpec spec;
	double position;
	AUDIO_STREAM_SEGMENT *next;
};

struct AUDIO_STREAM_STRUCT
{
	VOICE voice;
	AUDIO_STREAM_SEGMENT *segments;
	AUDIO_STREAM_SEGMENT *playing;
};

extern int sound_volume_table[256];

static SDL_Mutex *lock;
static VOICE *voices;
static SDL_AudioStream *output;

static float gain(float volume)
{
	return volume <= DSBVOLUME_MIN ? 0.0f : powf(10.0f, volume / 2000.0f);
}

static void mix_voice(VOICE *voice, float *out, int count)
{
	int channels = voice->format.nChannels;
	int frames = voice->size / (2 * channels);
	float left = gain(voice->volume - (voice->pan > 0.0f ? voice->pan : 0.0f)) / 32768.0f;
	float right = gain(voice->volume + (voice->pan < 0.0f ? voice->pan : 0.0f)) / 32768.0f;
	float left_step, right_step;
	int i;

	if (!voice->started)
	{
		voice->left = left;
		voice->right = right;
		voice->started = 1;
	}
	left_step = (left - voice->left) / count;
	right_step = (right - voice->right) / count;

	for (i = 0; i < count && voice->playing; i++)
	{
		int at = (int)voice->position;
		int next = at + 1 < frames ? at + 1 : voice->looping ? 0 : at;
		float part = (float)(voice->position - at);
		const short *a = voice->data + at * channels;
		const short *b = voice->data + next * channels;

		/* ponytail: linear, so sounds played much faster than recorded get some noise; a better filter if it can be heard */
		voice->left += left_step;
		voice->right += right_step;
		out[2 * i] += (a[0] + (b[0] - a[0]) * part) * voice->left;
		out[2 * i + 1] += (a[channels - 1] + (b[channels - 1] - a[channels - 1]) * part) * voice->right;
		voice->position += voice->step;
		if (voice->position >= frames)
		{
			voice->position = voice->looping ? fmod(voice->position, frames) : 0.0;
			voice->playing = voice->looping;
		}
	}
}

static void SDLCALL mix(void *data, SDL_AudioStream *stream, int needed, int total)
{
	float out[2 * BLOCK];

	for (; needed > 0; needed -= sizeof(out))
	{
		VOICE *voice;

		memset(out, 0, sizeof(out));
		SDL_LockMutex(lock);

		for (voice = voices; voice; voice = voice->next)
		{
			if (voice->playing)
				mix_voice(voice, out, BLOCK);
		}

		SDL_UnlockMutex(lock);
		SDL_PutAudioStreamData(stream, out, sizeof(out));
	}
}

static void open_output(void *data)
{
	SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, RATE};

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
		return;
	output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, mix, NULL);
	if (output)
		SDL_ResumeAudioStreamDevice(output);
}

static void add_voice(VOICE *voice)
{
	SDL_LockMutex(lock);
	voice->next = voices;
	voices = voice;
	SDL_UnlockMutex(lock);
}

static void remove_voice(VOICE *voice)
{
	VOICE **at;

	SDL_LockMutex(lock);

	for (at = &voices; *at && *at != voice; at = &(*at)->next)
		;

	if (*at)
		*at = voice->next;
	SDL_UnlockMutex(lock);
}

static void start_voice(VOICE *voice, int looping)
{
	SDL_LockMutex(lock);
	voice->looping = looping;
	if (!voice->playing)
		voice->started = 0;
	voice->playing = voice->size > 0;
	SDL_UnlockMutex(lock);
}

/* the sound buffers */

static HRESULT __stdcall succeed()
{
	return OK;
}

static HRESULT __stdcall buffer_query(IDirectSoundBuffer8 *self, const void *iid, void **object)
{
	((VOICE *)self)->flags += 0x1000000;		/* the references, above DirectSound's flags */
	*object = self;
	return OK;
}

static ULONG __stdcall buffer_release(IDirectSoundBuffer8 *self)
{
	VOICE *voice = (VOICE *)self;

	if (voice->flags >> 24)
	{
		voice->flags -= 0x1000000;
		return 1;
	}
	remove_voice(voice);
	free(voice->data);
	free(voice);
	return 0;
}

static HRESULT __stdcall buffer_get_caps(IDirectSoundBuffer8 *self, void *caps)
{
	((DSBCAPS *)caps)->dwFlags = ((VOICE *)self)->flags & 0xffffff;
	((DSBCAPS *)caps)->dwBufferBytes = ((VOICE *)self)->size;
	return OK;
}

static HRESULT __stdcall buffer_get_format(IDirectSoundBuffer8 *self, void *format, DWORD size, DWORD *written)
{
	if (format)
		memcpy(format, &((VOICE *)self)->format, SDL_min(size, sizeof(WAVEFORMATEX)));
	if (written)
		*written = sizeof(WAVEFORMATEX);
	return OK;
}

static HRESULT __stdcall buffer_get_status(IDirectSoundBuffer8 *self, DWORD *status)
{
	*status = ((VOICE *)self)->playing ? DSBSTATUS_PLAYING : 0;
	return OK;
}

/* always the whole buffer, the only way the game does it */
static HRESULT __stdcall buffer_lock(IDirectSoundBuffer8 *self, DWORD offset, DWORD size, void **data1, DWORD *size1, void **data2, DWORD *size2, DWORD flags)
{
	*data1 = ((VOICE *)self)->data;
	*size1 = ((VOICE *)self)->size;
	return OK;
}

static HRESULT __stdcall buffer_play(IDirectSoundBuffer8 *self, DWORD reserved, DWORD priority, DWORD flags)
{
	start_voice((VOICE *)self, flags & DSBPLAY_LOOPING);
	return OK;
}

static HRESULT __stdcall buffer_stop(IDirectSoundBuffer8 *self)
{
	SDL_LockMutex(lock);
	((VOICE *)self)->playing = 0;
	SDL_UnlockMutex(lock);
	return OK;
}

static HRESULT __stdcall buffer_set_position(IDirectSoundBuffer8 *self, DWORD position)
{
	SDL_LockMutex(lock);
	((VOICE *)self)->position = position / ((VOICE *)self)->format.nBlockAlign;
	SDL_UnlockMutex(lock);
	return OK;
}

static HRESULT __stdcall buffer_set_volume(IDirectSoundBuffer8 *self, LONG volume)
{
	((VOICE *)self)->volume = volume;
	return OK;
}

static HRESULT __stdcall buffer_set_pan(IDirectSoundBuffer8 *self, LONG pan)
{
	((VOICE *)self)->pan = pan;
	return OK;
}

static HRESULT __stdcall buffer_set_frequency(IDirectSoundBuffer8 *self, DWORD frequency)
{
	((VOICE *)self)->step = (double)(frequency ? frequency : ((VOICE *)self)->format.nSamplesPerSec) / RATE;
	return OK;
}

static const IDirectSoundBuffer8Vtbl buffer_vtbl =
{
	.QueryInterface = buffer_query, .Release = buffer_release, .GetCaps = buffer_get_caps, .GetFormat = buffer_get_format, .GetStatus = buffer_get_status,
	.Lock = buffer_lock, .Unlock = (void *)succeed, .Play = buffer_play, .Stop = buffer_stop, .SetCurrentPosition = buffer_set_position,
	.SetVolume = buffer_set_volume, .SetPan = buffer_set_pan, .SetFrequency = buffer_set_frequency, .SetFX = (void *)succeed
};

static HRESULT __stdcall create_buffer(IDirectSound8 *self, const DSBUFFERDESC *desc, IDirectSoundBuffer **buffer, IUnknown *outer)
{
	VOICE *voice;

	if (desc->dwFlags & DSBCAPS_LOCHARDWARE || desc->lpwfxFormat->wFormatTag != WAVE_FORMAT_PCM || desc->lpwfxFormat->wBitsPerSample != 16)
		return FAILED;
	voice = calloc(1, sizeof(VOICE));
	voice->vtbl = &buffer_vtbl;
	voice->flags = desc->dwFlags;
	voice->format = *desc->lpwfxFormat;
	voice->size = desc->dwBufferBytes;
	voice->data = calloc(1, voice->size);
	voice->step = (double)voice->format.nSamplesPerSec / RATE;
	add_voice(voice);
	*buffer = (IDirectSoundBuffer *)voice;
	return OK;
}

static HRESULT __stdcall get_caps(IDirectSound8 *self, DSCAPS *caps)
{
	caps->dwMinSecondarySampleRate = 100;		/* as Windows says */
	caps->dwMaxSecondarySampleRate = 200000;
	return OK;
}

static ULONG __stdcall release(IDirectSound8 *self)
{
	SDL_DestroyAudioStream(output);
	output = NULL;
	return 0;
}

HRESULT WINAPI DirectSoundCreate8(const GUID *device, IDirectSound8 **direct_sound, IUnknown *outer)
{
	static const IDirectSound8Vtbl vtbl =
	{
		.Release = release, .CreateSoundBuffer = create_buffer, .GetCaps = get_caps, .SetCooperativeLevel = (void *)succeed
	};
	static IDirectSound8 object = {&vtbl};

	lock = SDL_CreateMutex();
	linux_in_main_thread(open_output, NULL);
	*direct_sound = &object;
	return output ? OK : FAILED;
}

/* the streams; the files are short and are decoded as they are loaded. The game passes 4-byte pointers. */

void initialise_audio_stream_system(void)
{
}

void deinitialise_audio_stream_system(void)
{
}

AUDIO_STREAM *__ptr32 create_audio_stream(void)
{
	AUDIO_STREAM *stream = calloc(1, sizeof(AUDIO_STREAM));

	add_voice(&stream->voice);
	return stream;
}

void destroy_audio_stream(void *__ptr32 game_stream)
{
	AUDIO_STREAM *stream = game_stream;
	AUDIO_STREAM_SEGMENT *segment;

	remove_voice(&stream->voice);

	while ((segment = stream->segments))
	{
		stream->segments = segment->next;
		SDL_free(segment->data);
		free(segment);
	}

	free(stream);
}

AUDIO_STREAM_SEGMENT *__ptr32 load_audio_stream_segment(void *__ptr32 game_stream, char *__ptr32 filename)
{
	AUDIO_STREAM *stream = game_stream;
	AUDIO_STREAM_SEGMENT *segment = calloc(1, sizeof(AUDIO_STREAM_SEGMENT));
	SDL_AudioSpec spec;
	Uint8 *file;
	Uint8 *data;
	Uint32 size;
	int data_size;
	char path[1024];

	if (!SDL_LoadWAV(linux_path(path, filename), &spec, &file, &size))
	{
		free(segment);
		return NULL;
	}
	segment->spec = spec;
	segment->spec.format = SDL_AUDIO_S16;
	if (SDL_ConvertAudioSamples(&spec, file, size, &segment->spec, &data, &data_size))
	{
		segment->data = (short *)data;
		segment->size = data_size;
	}
	SDL_free(file);
	segment->next = stream->segments;
	stream->segments = segment;
	return segment;
}

static void play_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment, double position)
{
	stop_audio_stream(stream);
	stream->voice.data = segment->data;
	stream->voice.size = segment->size;
	stream->voice.format.nChannels = segment->spec.channels;
	stream->voice.step = (double)segment->spec.freq / RATE;
	stream->voice.position = position;
	stream->playing = segment;
	start_voice(&stream->voice, 0);
}

void play_audio_stream(AUDIO_STREAM *__ptr32 stream, AUDIO_STREAM_SEGMENT *__ptr32 segment)
{
	play_segment(stream, segment, 0.0);
}

void pause_audio_stream(void *__ptr32 game_stream, void *__ptr32 game_segment)
{
	AUDIO_STREAM *stream = game_stream;
	AUDIO_STREAM_SEGMENT *segment = game_segment;

	segment->position = stream->voice.position;
	stop_audio_stream(stream);
}

void resume_audio_stream(void *__ptr32 game_stream, void *__ptr32 game_segment)
{
	AUDIO_STREAM *stream = game_stream;
	AUDIO_STREAM_SEGMENT *segment = game_segment;

	play_segment(stream, segment, segment->position);
}

void stop_audio_stream(AUDIO_STREAM *__ptr32 stream)
{
	SDL_LockMutex(lock);
	stream->voice.playing = 0;
	stream->playing = NULL;
	SDL_UnlockMutex(lock);
}

/* returns 1 once when the file has been played to its end */
int update_audio_stream(void *__ptr32 game_stream)
{
	AUDIO_STREAM *stream = game_stream;

	if (!stream->playing || stream->voice.playing)
		return 0;
	stream->playing = NULL;
	return 1;
}

int get_audio_stream_playing(AUDIO_STREAM *__ptr32 stream, AUDIO_STREAM_SEGMENT *__ptr32 segment)
{
	return stream->playing == segment && stream->voice.playing;
}

void set_audio_stream_volume(AUDIO_STREAM *__ptr32 stream, float volume)
{
	stream->voice.volume = sound_volume_table[(int)(volume * 255.0f)];
}

/* the music: a thread decodes the whole file (some 40 MB, in less than a second), then it is played like the other sounds */

static VOICE music;
static int music_number;		/* counts the requests: a thread that has been overtaken by another throws its file away */
static char music_wanted;		/* playing, or going to when it is decoded */
static void (*music_finished)(void);

typedef struct { int number; char path[1024]; } MUSIC_REQUEST;

static short *decode_music(const char *path, int *size, int *channels, int *rate)
{
	AVFormatContext *file = NULL;
	AVCodecContext *decoder = NULL;
	AVPacket *packet = av_packet_alloc();
	AVFrame *frame = av_frame_alloc();
	const AVCodec *codec;
	short *data = NULL;
	int used = 0;
	int space = 0;
	int number;

	if (avformat_open_input(&file, path, NULL, NULL) < 0 || avformat_find_stream_info(file, NULL) < 0)
		goto done;
	number = av_find_best_stream(file, AVMEDIA_TYPE_AUDIO, -1, -1, &codec, 0);
	if (number < 0 || !(decoder = avcodec_alloc_context3(codec)) || avcodec_parameters_to_context(decoder, file->streams[number]->codecpar) < 0
		|| avcodec_open2(decoder, codec, NULL) < 0 || decoder->sample_fmt != AV_SAMPLE_FMT_FLTP)
		goto done;
	*channels = SDL_min(decoder->ch_layout.nb_channels, 2);
	*rate = decoder->sample_rate;

	while (av_read_frame(file, packet) >= 0)
	{
		if (packet->stream_index == number)
			avcodec_send_packet(decoder, packet);
		av_packet_unref(packet);

		while (avcodec_receive_frame(decoder, frame) >= 0)
		{
			int i, c;

			if (used + frame->nb_samples * *channels > space)
			{
				short *larger;

				space = 2 * space + frame->nb_samples * *channels;
				larger = realloc(data, space * sizeof(short));
				if (!larger)
					goto done;
				data = larger;
			}

			for (i = 0; i < frame->nb_samples; i++)
			{
				for (c = 0; c < *channels; c++)
					data[used++] = (short)(SDL_clamp(((float *)frame->extended_data[c])[i], -1.0f, 1.0f) * 32767.0f);
			}
		}
	}

done:
	*size = used * sizeof(short);
	av_frame_free(&frame);
	av_packet_free(&packet);
	avcodec_free_context(&decoder);
	avformat_close_input(&file);
	return data;
}

static int SDLCALL load_music(void *data)
{
	MUSIC_REQUEST *request = data;
	int size = 0;
	int channels = 2;
	int rate = 44100;
	short *samples = decode_music(request->path, &size, &channels, &rate);

	SDL_LockMutex(lock);
	if (request->number == music_number)
	{
		short *old = music.data;

		music.data = samples;
		music.size = size;
		music.format.nChannels = channels;
		music.step = (double)rate / RATE;
		music.position = 0.0;
		music.started = 0;
		music.playing = music_wanted && size > 0;
		samples = old;
	}
	SDL_UnlockMutex(lock);
	free(samples);
	free(request);
	return 0;
}

static VOICE film;
static float film_volume;

/* The sound of the film in this file, decoded before it starts; NULL ends it. */
void linux_play_film_sound(const char *path)
{
	int channels = 2;
	int rate = 44100;

	if (!output)
		return;
	remove_voice(&film);
	free(film.data);
	memset(&film, 0, sizeof(film));
	if (!path)
		return;
	film.data = decode_music(path, &film.size, &channels, &rate);
	film.format.nChannels = channels;
	film.step = (double)rate / RATE;
	film.volume = film_volume;
	add_voice(&film);
	start_voice(&film, 0);
}

void linux_set_film_volume(int volume)
{
	film.volume = film_volume = volume;
}

void initialise_wma_system(void)
{
	music_finished = NULL;
	remove_voice(&music);		/* the game calls this twice */
	add_voice(&music);
}

void deinitialise_wma_system(void)
{
	stop_wma_file();
	remove_voice(&music);
}

static void set_music_playing(int playing)
{
	if (!lock)
		return;
	SDL_LockMutex(lock);
	music_wanted = playing;
	music.playing = playing && music.size > 0;
	SDL_UnlockMutex(lock);
}

void play_wma_file(char *__ptr32 filename)
{
	MUSIC_REQUEST *request;
	SDL_Thread *thread;

	if (!output)
		return;
	request = calloc(1, sizeof(MUSIC_REQUEST));
	linux_path(request->path, filename);
	SDL_LockMutex(lock);
	request->number = ++music_number;
	music_wanted = 1;
	music.playing = 0;
	music.size = 0;
	SDL_UnlockMutex(lock);
	thread = SDL_CreateThread(load_music, "music", request);
	if (thread)
		SDL_DetachThread(thread);
	else
		free(request);
}

void stop_wma_file(void)
{
	set_music_playing(0);
	music.position = 0.0;
}

void pause_wma_file(void)
{
	set_music_playing(0);
}

void resume_wma_file(void)
{
	set_music_playing(1);
}

int get_wma_file_playing(void)
{
	return music_wanted;
}

void set_wma_volume(float volume)
{
	music.volume = sound_volume_table[(int)(volume * 255.0f)];
}

void update_wma_system(void)
{
	int finished;

	if (!lock)
		return;
	SDL_LockMutex(lock);
	finished = music_wanted && !music.playing && music.size;
	SDL_UnlockMutex(lock);
	if (!finished || !music_finished)
		return;
	stop_wma_file();
	music_finished();
}

void register_wma_finished_callback_function(void (*__ptr32 function)(void))
{
	music_finished = function;
}
