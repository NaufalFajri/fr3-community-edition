/* Frame and real-time timing: QueryPerformanceCounter, or timeGetTime on a machine without one. The original switched to timeGetTime
   whenever the two differed by more than 2 ms, so its time could go back (fr3-re's docs/known-bugs/frame-rate-unlock.md). Original range
   0x40b010-0x40b3e1; file name unknown, names are ours. */

#include <limits.h>
#include <windows.h>
#include <mmsystem.h>

typedef union
{
	struct
	{
		DWORD LowPart;
		LONG HighPart;
	} u;
	__int64 QuadPart;
} LARGE_INTEGER;

BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *lpPerformanceCount);
BOOL WINAPI QueryPerformanceFrequency(LARGE_INTEGER *lpFrequency);

#pragma pack(4)
typedef struct TIMER_BASE
{
	DWORD time;
	LARGE_INTEGER count;
} TIMER_BASE;
#pragma pack()

float frame_time = 0.1f;
float frame_rate = 10.0f;
int timer_base_set = 0;
DWORD last_frame_time = 0;

double counter_tick_period;
LARGE_INTEGER previous_frame_count;
LARGE_INTEGER counter_frequency;
TIMER_BASE timer_base;
int use_performance_counter;

void reset_timer_base(void);
DWORD time_difference(DWORD now, DWORD then);

// FUNCTION: 0x40b010
void initialise_timer(void)
{
	last_frame_time = timeGetTime();
	frame_time = 1.0f / 30.0f;
	frame_rate = 30.0f;
	if (QueryPerformanceFrequency(&counter_frequency))
	{
		counter_tick_period = 1.0 / counter_frequency.QuadPart;
		QueryPerformanceCounter(&previous_frame_count);
		use_performance_counter = 1;
	}
	else
		use_performance_counter = 0;
	reset_timer_base();
}

// FUNCTION: 0x40b080
void reset_timer_base(void)
{
	timer_base.time = last_frame_time;
	timer_base.count = previous_frame_count;
	timer_base_set = 1;
}

static double get_seconds_since(LARGE_INTEGER *count, DWORD time)
{
	LARGE_INTEGER now;

	if (!use_performance_counter)
		return time_difference(timeGetTime(), time) * 0.001;
	QueryPerformanceCounter(&now);
	return (now.QuadPart - count->QuadPart) * counter_tick_period;
}

// FUNCTION: 0x40b0b0
void update_frame_time(void)
{
	frame_time = get_seconds_since(&previous_frame_count, last_frame_time);
	last_frame_time = timeGetTime();
	if (use_performance_counter)
		QueryPerformanceCounter(&previous_frame_count);
	if (frame_time < 0.001f)
		frame_time = 0.001f;
	frame_rate = 1.0f / frame_time;
}

// FUNCTION: 0x40b1b0
DWORD get_time_in_milliseconds(void)
{
	if (!timer_base_set)
		reset_timer_base();
	return get_seconds_since(&timer_base.count, timer_base.time) * 1000.0;
}

// FUNCTION: 0x40b290
DWORD get_time_in_tenths_of_milliseconds(void)
{
	if (!timer_base_set)
		reset_timer_base();
	return get_seconds_since(&timer_base.count, timer_base.time) * 10000.0;
}

// FUNCTION: 0x40b380
void deinitialise_timer(void)
{
}

// FUNCTION: 0x40b390
DWORD time_difference(DWORD now, DWORD then)
{
	double a, b;

	if (now < then)
	{
		a = now;
		b = then;
		b -= UINT_MAX + 1.0;	// timeGetTime started again from 0 (every 49.7 days): add one full round
		a -= b;
		return a;
	}
	return now - then;
}
