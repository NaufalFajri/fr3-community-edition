/* The films, decoded by FFmpeg: the pictures here, the sound by sound.c. Interface in x64.h, used by playmov.c. */
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include "platform.h"

static AVFormatContext *file;
static AVCodecContext *decoder;
static AVPacket *packet;
static AVFrame *frame;		/* the next one, until its time comes */
static AVFrame *shown;
static int stream;
static int frame_waiting;
static double length;		/* in seconds */
static Uint64 start;

/* bottom row first, as Windows' decoder gives them */
static void copy_picture(const AVFrame *picture, unsigned char *data, int pitch)
{
	int x, y;

	for (y = 0; y < picture->height; y++)
	{
		const Uint8 *luma = picture->data[0] + y * picture->linesize[0];
		const Uint8 *blue = picture->data[1] + y / 2 * picture->linesize[1];
		const Uint8 *red = picture->data[2] + y / 2 * picture->linesize[2];
		unsigned char *pixel = data + (picture->height - 1 - y) * pitch;

		for (x = 0; x < picture->width; x++, pixel += 4)
		{
			int l = 298 * (luma[x] - 16) + 128;		/* BT.601 */
			int u = blue[x / 2] - 128;
			int v = red[x / 2] - 128;

			pixel[0] = SDL_clamp((l + 516 * u) >> 8, 0, 255);
			pixel[1] = SDL_clamp((l - 100 * u - 208 * v) >> 8, 0, 255);
			pixel[2] = SDL_clamp((l + 409 * v) >> 8, 0, 255);
			pixel[3] = 255;
		}
	}
}

static int decode_frame(void)
{
	while (avcodec_receive_frame(decoder, frame) < 0)
	{
		if (av_read_frame(file, packet) < 0)
			return 0;
		if (packet->stream_index == stream)
			avcodec_send_packet(decoder, packet);
		av_packet_unref(packet);
	}

	return 1;
}

int film_open(const char *filename, int sound, int *width, int *height)
{
	const AVCodec *codec;
	char path[1024];

	film_close();
	linux_path(path, filename);
	if (avformat_open_input(&file, path, NULL, NULL) < 0)
		return 0;
	if (avformat_find_stream_info(file, NULL) < 0 || file->duration <= 0
		|| (stream = av_find_best_stream(file, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0)) < 0
		|| !(decoder = avcodec_alloc_context3(codec)) || avcodec_parameters_to_context(decoder, file->streams[stream]->codecpar) < 0
		|| avcodec_open2(decoder, codec, NULL) < 0 || decoder->pix_fmt != AV_PIX_FMT_YUV420P)
	{
		film_close();
		return 0;
	}
	packet = av_packet_alloc();
	frame = av_frame_alloc();
	shown = av_frame_alloc();
	*width = decoder->width;
	*height = decoder->height;
	length = (double)file->duration / AV_TIME_BASE;
	if (sound)
		linux_play_film_sound(path);
	start = SDL_GetTicks();
	return 1;
}

/* Copies the picture for now to data. Returns 0 when the film is over. */
int film_update(unsigned char *data, int pitch)
{
	double now = (SDL_GetTicks() - start) / 1000.0;

	if (!file)
		return 0;

	while (frame_waiting || (frame_waiting = decode_frame()))
	{
		if (frame->best_effort_timestamp * av_q2d(file->streams[stream]->time_base) > now)
			break;
		av_frame_unref(shown);
		av_frame_move_ref(shown, frame);
		frame_waiting = 0;
	}

	if (shown->data[0] && shown->width == decoder->width && shown->height == decoder->height)
		copy_picture(shown, data, pitch);
	return now < length;
}

void film_set_volume(int volume)
{
	linux_set_film_volume(volume);
}

void film_close(void)
{
	linux_play_film_sound(NULL);
	av_frame_free(&frame);
	av_frame_free(&shown);
	av_packet_free(&packet);
	avcodec_free_context(&decoder);
	avformat_close_input(&file);
	frame_waiting = 0;
}
