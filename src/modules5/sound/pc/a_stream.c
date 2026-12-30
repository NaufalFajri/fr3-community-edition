/* \modules5\sound\pc\a_stream.c: audio streams (speech WAV files).
   Replaces legacy DirectMusic 8 with a DirectSound 8 + in-memory MS-ADPCM/PCM WAV decoder
   for zero-latency playback on Windows and full compatibility under Wine. */

#include <string.h>
#include <stdio.h>
#include <windows.h>
#include <mmreg.h>
#include <dsound.h>
#include <safemem.h>
#include <files.h>
#include <debug.h>
#include <soundsys.h>
#include <a_stream.h>

extern IDirectSound8 *direct_sound;
extern int sound_volume_table[256];

HANDLE WINAPI GetProcessHeap(void);
void *WINAPI HeapAlloc(HANDLE hHeap, DWORD dwFlags, size_t dwBytes);
BOOL WINAPI HeapFree(HANDLE hHeap, DWORD dwFlags, void *lpMem);

#define CHUNK_ID_RIFF 0x46464952
#define CHUNK_ID_WAVE 0x45564157
#define CHUNK_ID_FMT  0x20746d66
#define CHUNK_ID_FACT 0x74636166
#define CHUNK_ID_DATA 0x61746164

struct AUDIO_STREAM_SEGMENT_STRUCT
{
	unsigned char *raw_data;
	unsigned int raw_size;
	DWORD pause_position;
	struct AUDIO_STREAM_SEGMENT_STRUCT *prev;
	struct AUDIO_STREAM_SEGMENT_STRUCT *next;
};

#define MAX_ACTIVE_SPEECH_VOICES 8

typedef struct
{
	IDirectSoundBuffer *buffer;
	AUDIO_STREAM_SEGMENT *segment;
	unsigned int order;
} ACTIVE_SPEECH_VOICE;

struct AUDIO_STREAM_STRUCT
{
	ACTIVE_SPEECH_VOICE active[MAX_ACTIVE_SPEECH_VOICES];
	unsigned int next_order;
	AUDIO_STREAM_SEGMENT *segments;
	AUDIO_STREAM_SEGMENT *playing;
	int volume_db;
	struct AUDIO_STREAM_STRUCT *prev;
	struct AUDIO_STREAM_STRUCT *next;
};

MEMORY_POOL audio_stream_memory_pool = NO_MEMORY_POOL;
AUDIO_STREAM *audio_streams = 0;
int audio_stream_system_initialised = 0;

static const int ms_adpcm_adapt_table[16] =
{
	230, 230, 230, 230, 307, 409, 512, 614,
	768, 614, 512, 409, 307, 230, 230, 230
};

static const short ms_adpcm_default_coef[7][2] =
{
	{ 256,    0 },
	{ 512, -256 },
	{   0,    0 },
	{ 192,   64 },
	{ 240,    0 },
	{ 460, -208 },
	{ 392, -232 }
};

static unsigned short read_u16(const unsigned char *p)
{
	return (unsigned short)(p[0] | (p[1] << 8));
}

static short read_s16(const unsigned char *p)
{
	return (short)read_u16(p);
}

static unsigned int read_u32(const unsigned char *p)
{
	return (unsigned int)p[0] | ((unsigned int)p[1] << 8) | ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

static short clamp_s16(int v)
{
	if (v > 32767)
		return 32767;
	if (v < -32768)
		return -32768;
	return (short)v;
}

static short *decode_wav_to_pcm16(const unsigned char *wav, unsigned int wav_size, WAVEFORMATEX *out_wfx, unsigned int *out_bytes)
{
	const unsigned char *fmt_ptr = 0;
	unsigned int fmt_size = 0;
	const unsigned char *data_ptr = 0;
	unsigned int data_size = 0;
	unsigned int fact_samples = 0;
	unsigned int pos;
	unsigned short format_tag;
	unsigned short channels;
	unsigned int sample_rate;
	unsigned short block_align;
	unsigned short bits_per_sample;
	short *pcm = 0;
	unsigned int pcm_bytes = 0;

	if (!wav || wav_size < 12)
		return 0;
	if (read_u32(wav) != CHUNK_ID_RIFF || read_u32(wav + 8) != CHUNK_ID_WAVE)
		return 0;

	pos = 12;
	while (pos + 8 <= wav_size)
	{
		unsigned int id = read_u32(wav + pos);
		unsigned int sz = read_u32(wav + pos + 4);
		pos += 8;
		if (pos + sz > wav_size)
			sz = wav_size - pos;

		if (id == CHUNK_ID_FMT)
		{
			fmt_ptr = wav + pos;
			fmt_size = sz;
		}
		else if (id == CHUNK_ID_FACT && sz >= 4)
		{
			fact_samples = read_u32(wav + pos);
		}
		else if (id == CHUNK_ID_DATA)
		{
			data_ptr = wav + pos;
			data_size = sz;
		}
		pos += sz + (sz & 1);
	}

	if (!fmt_ptr || fmt_size < 16 || !data_ptr || data_size == 0)
		return 0;

	format_tag = read_u16(fmt_ptr + 0);
	channels = read_u16(fmt_ptr + 2);
	sample_rate = read_u32(fmt_ptr + 4);
	block_align = read_u16(fmt_ptr + 12);
	bits_per_sample = read_u16(fmt_ptr + 14);

	if (channels < 1 || channels > 2 || sample_rate == 0)
		return 0;

	if (format_tag == 1)
	{
		if (bits_per_sample == 16)
		{
			pcm_bytes = data_size & ~1u;
			pcm = (short *)HeapAlloc(GetProcessHeap(), 0, pcm_bytes);
			if (!pcm)
				return 0;
			memcpy(pcm, data_ptr, pcm_bytes);
		}
		else if (bits_per_sample == 8)
		{
			unsigned int i;

			pcm_bytes = data_size * 2;
			pcm = (short *)HeapAlloc(GetProcessHeap(), 0, pcm_bytes);
			if (!pcm)
				return 0;
			for (i = 0; i < data_size; i++)
				pcm[i] = (short)(((int)data_ptr[i] - 128) << 8);
		}
		else
			return 0;
	}
	else if (format_tag == 2)
	{
		unsigned short samples_per_block;
		unsigned short num_coef;
		short coef[16][2];
		unsigned int num_blocks;
		unsigned int max_frames;
		unsigned int out_samples = 0;
		unsigned int max_out_samples;
		unsigned int b;
		unsigned int i;

		if (block_align < (unsigned short)(7 * channels) || fmt_size < 22)
			return 0;
		samples_per_block = read_u16(fmt_ptr + 18);
		num_coef = read_u16(fmt_ptr + 20);
		if (num_coef == 0 || num_coef > 16 || fmt_size < (unsigned int)(22 + num_coef * 4))
		{
			num_coef = 7;
			for (i = 0; i < 7; i++)
			{
				coef[i][0] = ms_adpcm_default_coef[i][0];
				coef[i][1] = ms_adpcm_default_coef[i][1];
			}
		}
		else
		{
			for (i = 0; i < num_coef; i++)
			{
				coef[i][0] = read_s16(fmt_ptr + 22 + i * 4);
				coef[i][1] = read_s16(fmt_ptr + 22 + i * 4 + 2);
			}
		}
		if (samples_per_block == 0)
			samples_per_block = (unsigned short)(((block_align - 7 * channels) * 2) / channels + 2);

		num_blocks = (data_size + block_align - 1) / block_align;
		max_frames = num_blocks * samples_per_block;
		max_out_samples = max_frames * channels;
		pcm = (short *)HeapAlloc(GetProcessHeap(), 0, max_out_samples * sizeof(short));
		if (!pcm)
			return 0;

		for (b = 0; b < num_blocks; b++)
		{
			const unsigned char *blk = data_ptr + b * block_align;
			unsigned int blk_len = data_size - b * block_align;
			int pred_idx[2];
			int delta[2];
			int samp1[2];
			int samp2[2];
			unsigned int p = 0;
			int c;
			unsigned int byte_idx;
			int ch_turn = 0;
			unsigned int block_frames = 0;

			if (blk_len > block_align)
				blk_len = block_align;
			if (blk_len < (unsigned int)(7 * channels))
				break;

			for (c = 0; c < channels; c++)
			{
				pred_idx[c] = blk[p++];
				if (pred_idx[c] >= num_coef)
					pred_idx[c] = 0;
			}
			for (c = 0; c < channels; c++)
			{
				delta[c] = read_s16(blk + p);
				p += 2;
			}
			for (c = 0; c < channels; c++)
			{
				samp1[c] = read_s16(blk + p);
				p += 2;
			}
			for (c = 0; c < channels; c++)
			{
				samp2[c] = read_s16(blk + p);
				p += 2;
			}

			for (c = 0; c < channels; c++)
				if (out_samples < max_out_samples)
					pcm[out_samples++] = clamp_s16(samp2[c]);
			for (c = 0; c < channels; c++)
				if (out_samples < max_out_samples)
					pcm[out_samples++] = clamp_s16(samp1[c]);
			block_frames = 2;

			for (byte_idx = p; byte_idx < blk_len && block_frames < samples_per_block; byte_idx++)
			{
				int nibs[2];
				int n;

				nibs[0] = (blk[byte_idx] >> 4) & 0x0f;
				nibs[1] = blk[byte_idx] & 0x0f;

				for (n = 0; n < 2 && block_frames < samples_per_block; n++)
				{
					int nib = nibs[n];
					int signed_nib = (nib >= 8) ? (nib - 16) : nib;
					int ch = ch_turn;
					int predicted = ((samp1[ch] * coef[pred_idx[ch]][0]) + (samp2[ch] * coef[pred_idx[ch]][1])) / 256;
					int sample = clamp_s16(predicted + signed_nib * delta[ch]);

					samp2[ch] = samp1[ch];
					samp1[ch] = sample;
					delta[ch] = (ms_adpcm_adapt_table[nib] * delta[ch]) / 256;
					if (delta[ch] < 16)
						delta[ch] = 16;

					if (out_samples < max_out_samples)
						pcm[out_samples++] = (short)sample;

					ch_turn++;
					if (ch_turn >= channels)
					{
						ch_turn = 0;
						block_frames++;
					}
				}
			}
		}

		if (fact_samples > 0 && fact_samples * channels < out_samples)
			out_samples = fact_samples * channels;
		pcm_bytes = out_samples * sizeof(short);
	}
	else
		return 0;

	if (pcm_bytes == 0)
	{
		HeapFree(GetProcessHeap(), 0, pcm);
		return 0;
	}

	memset(out_wfx, 0, sizeof(*out_wfx));
	out_wfx->wFormatTag = WAVE_FORMAT_PCM;
	out_wfx->nChannels = channels;
	out_wfx->nSamplesPerSec = sample_rate;
	out_wfx->wBitsPerSample = 16;
	out_wfx->nBlockAlign = (WORD)(channels * 2);
	out_wfx->nAvgBytesPerSec = sample_rate * out_wfx->nBlockAlign;
	*out_bytes = pcm_bytes;
	return pcm;
}

static void release_active_voice(ACTIVE_SPEECH_VOICE *voice)
{
	if (voice && voice->buffer)
	{
		voice->buffer->lpVtbl->Stop(voice->buffer);
		voice->buffer->lpVtbl->Release(voice->buffer);
		voice->buffer = 0;
		voice->segment = 0;
		voice->order = 0;
	}
}

static void release_stream_buffer(AUDIO_STREAM *stream)
{
	int i;

	if (!stream)
		return;
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
		release_active_voice(&stream->active[i]);
}

static void reap_finished_voices(AUDIO_STREAM *stream)
{
	int i;

	if (!stream)
		return;
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
	{
		if (stream->active[i].buffer)
		{
			DWORD status = 0;

			if (stream->active[i].buffer->lpVtbl->GetStatus(stream->active[i].buffer, &status) < 0 || !(status & DSBSTATUS_PLAYING))
				release_active_voice(&stream->active[i]);
		}
	}
}

static int find_free_voice_slot(AUDIO_STREAM *stream)
{
	int i;
	int oldest = 0;

	reap_finished_voices(stream);
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
	{
		if (!stream->active[i].buffer)
			return i;
		if (stream->active[i].order < stream->active[oldest].order)
			oldest = i;
	}
	release_active_voice(&stream->active[oldest]);
	return oldest;
}

static void release_audio_stream_segment(AUDIO_STREAM_SEGMENT *segment)
{
	if (segment && segment->raw_data)
	{
		HeapFree(GetProcessHeap(), 0, segment->raw_data);
		segment->raw_data = 0;
		segment->raw_size = 0;
	}
}

static void add_audio_stream_segment(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	segment->prev = 0;
	segment->next = stream->segments;
	if (stream->segments)
		stream->segments->prev = segment;
	stream->segments = segment;
}

static void play_segment_from_position(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment, DWORD byte_pos)
{
	WAVEFORMATEX wfx;
	unsigned int pcm_bytes = 0;
	short *pcm;
	DSBUFFERDESC desc;
	IDirectSoundBuffer *buffer = 0;
	void *lock_ptr1 = 0;
	void *lock_ptr2 = 0;
	DWORD lock_bytes1 = 0;
	DWORD lock_bytes2 = 0;
	int slot;

	if (!stream || !segment || !segment->raw_data || !direct_sound)
		return;

	pcm = decode_wav_to_pcm16(segment->raw_data, segment->raw_size, &wfx, &pcm_bytes);
	if (!pcm)
		return;

	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	desc.dwFlags = DSBCAPS_LOCDEFER | DSBCAPS_CTRLVOLUME;
	desc.dwBufferBytes = pcm_bytes;
	desc.lpwfxFormat = &wfx;

	if (direct_sound->lpVtbl->CreateSoundBuffer(direct_sound, &desc, &buffer, 0) < 0)
	{
		HeapFree(GetProcessHeap(), 0, pcm);
		return;
	}

	if (buffer->lpVtbl->Lock(buffer, 0, pcm_bytes, &lock_ptr1, &lock_bytes1, &lock_ptr2, &lock_bytes2, 0) >= 0)
	{
		if (lock_ptr1 && lock_bytes1)
			memcpy(lock_ptr1, pcm, lock_bytes1);
		if (lock_ptr2 && lock_bytes2)
			memcpy(lock_ptr2, (const unsigned char *)pcm + lock_bytes1, lock_bytes2);
		buffer->lpVtbl->Unlock(buffer, lock_ptr1, lock_bytes1, lock_ptr2, lock_bytes2);
	}
	HeapFree(GetProcessHeap(), 0, pcm);

	slot = find_free_voice_slot(stream);
	stream->active[slot].buffer = buffer;
	stream->active[slot].segment = segment;
	stream->active[slot].order = ++stream->next_order;

	buffer->lpVtbl->SetVolume(buffer, stream->volume_db);
	if (byte_pos < pcm_bytes)
		buffer->lpVtbl->SetCurrentPosition(buffer, byte_pos);
	buffer->lpVtbl->Play(buffer, 0, 0, 0);
	stream->playing = segment;
}

// FUNCTION: 0x475e90
void initialise_audio_stream_system(void)
{
	audio_stream_system_initialised = 1;
	audio_stream_memory_pool = create_memory_pool("Sound Streaming System");
}

// FUNCTION: 0x475eb0
void deinitialise_audio_stream_system(void)
{
	AUDIO_STREAM *stream;
	AUDIO_STREAM *next_stream;

	if (!audio_stream_system_initialised)
		return;

	for (stream = audio_streams; stream; stream = next_stream)
	{
		AUDIO_STREAM_SEGMENT *segment;
		AUDIO_STREAM_SEGMENT *next_segment;

		next_stream = stream->next;
		release_stream_buffer(stream);

		for (segment = stream->segments; segment; segment = next_segment)
		{
			next_segment = segment->next;
			release_audio_stream_segment(segment);
			safe_free(audio_stream_memory_pool, segment);
		}

		safe_free(audio_stream_memory_pool, stream);
	}

	audio_streams = 0;
	audio_stream_system_initialised = 0;
}

// FUNCTION: 0x475f20
AUDIO_STREAM *create_audio_stream(void)
{
	AUDIO_STREAM *stream;

	if (!audio_stream_system_initialised || !direct_sound)
		return 0;

	stream = safe_malloc_aligned_memory(audio_stream_memory_pool, sizeof(AUDIO_STREAM), 0);
	memset(stream, 0, sizeof(AUDIO_STREAM));
	stream->volume_db = DSBVOLUME_MAX;
	stream->prev = 0;
	stream->next = audio_streams;
	if (audio_streams)
		audio_streams->prev = stream;
	audio_streams = stream;
	return stream;
}

// FUNCTION: 0x475ff0
void destroy_audio_stream(AUDIO_STREAM *stream)
{
	AUDIO_STREAM_SEGMENT *segment;
	AUDIO_STREAM_SEGMENT *next_segment;

	if (!audio_stream_system_initialised || !stream)
		return;

	release_stream_buffer(stream);

	for (segment = stream->segments; segment; segment = next_segment)
	{
		next_segment = segment->next;
		release_audio_stream_segment(segment);
		safe_free(audio_stream_memory_pool, segment);
	}

	if (stream->prev)
		stream->prev->next = stream->next;
	else
		audio_streams = stream->next;
	if (stream->next)
		stream->next->prev = stream->prev;

	safe_free(audio_stream_memory_pool, stream);
}

// FUNCTION: 0x476160
AUDIO_STREAM_SEGMENT *load_audio_stream_segment(AUDIO_STREAM *stream, char *filename)
{
	FILE *fp;
	long size;
	unsigned char *buf;
	AUDIO_STREAM_SEGMENT *segment;

	if (!stream || !filename || !filename[0])
		return 0;

	fp = fopen(filename, "rb");
	if (!fp)
		return 0;
	fseek(fp, 0, SEEK_END);
	size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (size <= 0)
	{
		fclose(fp);
		return 0;
	}
	buf = (unsigned char *)HeapAlloc(GetProcessHeap(), 0, (size_t)size);
	if (!buf)
	{
		fclose(fp);
		return 0;
	}
	if (fread(buf, 1, (size_t)size, fp) != (size_t)size)
	{
		HeapFree(GetProcessHeap(), 0, buf);
		fclose(fp);
		return 0;
	}
	fclose(fp);

	segment = safe_malloc_aligned_memory(audio_stream_memory_pool, sizeof(AUDIO_STREAM_SEGMENT), 0);
	memset(segment, 0, sizeof(AUDIO_STREAM_SEGMENT));
	segment->raw_data = buf;
	segment->raw_size = (unsigned int)size;
	add_audio_stream_segment(stream, segment);
	return segment;
}

// FUNCTION: 0x476250
int update_audio_stream(AUDIO_STREAM *stream)
{
	int i;

	if (!stream)
		return 0;
	reap_finished_voices(stream);
	if (!stream->playing)
		return 0;
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
	{
		if (stream->active[i].buffer && stream->active[i].segment == stream->playing)
			return 0;
	}
	stream->playing = 0;
	return 1;
}

// FUNCTION: 0x476320
void play_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	if (!stream || !segment)
		return;
	segment->pause_position = 0;
	play_segment_from_position(stream, segment, 0);
}

// FUNCTION: 0x476370
void pause_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	int i;

	if (!stream || !segment)
		return;
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
	{
		if (stream->active[i].buffer && stream->active[i].segment == segment)
		{
			DWORD play_cursor = 0;
			DWORD write_cursor = 0;

			if (stream->active[i].buffer->lpVtbl->GetCurrentPosition(stream->active[i].buffer, &play_cursor, &write_cursor) >= 0)
				segment->pause_position = play_cursor;
			release_active_voice(&stream->active[i]);
		}
	}
	if (stream->playing == segment)
		stream->playing = 0;
}

// FUNCTION: 0x476560
void resume_audio_stream(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	if (!stream || !segment)
		return;
	play_segment_from_position(stream, segment, segment->pause_position);
}

// FUNCTION: 0x476640
void stop_audio_stream(AUDIO_STREAM *stream)
{
	if (!stream)
		return;
	release_stream_buffer(stream);
	stream->playing = 0;
}

// FUNCTION: 0x476670
void set_audio_stream_volume(AUDIO_STREAM *stream, float volume)
{
	int index;
	int i;

	if (!stream)
		return;
	if (volume < 0.0f)
		volume = 0.0f;
	else if (volume > 1.0f)
		volume = 1.0f;
	index = (int)(volume * 255.0f);
	stream->volume_db = sound_volume_table[index];
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
	{
		if (stream->active[i].buffer)
			stream->active[i].buffer->lpVtbl->SetVolume(stream->active[i].buffer, stream->volume_db);
	}
}

// FUNCTION: 0x4766e0
int get_audio_stream_playing(AUDIO_STREAM *stream, AUDIO_STREAM_SEGMENT *segment)
{
	int i;

	if (!stream || !segment)
		return 0;
	reap_finished_voices(stream);
	for (i = 0; i < MAX_ACTIVE_SPEECH_VOICES; i++)
	{
		if (stream->active[i].buffer && stream->active[i].segment == segment)
			return 1;
	}
	return 0;
}
