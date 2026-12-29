/* \fr3\source\misc\timeaccl.c: time acceleration (slow motion, pause) and the fixed frame rates the game steps at.
   Original range 0x4f8eb0-0x4f9656. Names from FR2's timeaccl.c where it has the function; the rest are ours. */

#include <math.h>
#include <windows.h>
#include <debug.h>
#include <frametime.h>
#include <entity.h>
#include <replay.h>
#include <timeaccl.h>
#include <physics.h>
#include <stubs40c8f0.h>
#include <dirdraw.h>
#include <gf_funcs.h>
#include <gf_extrn.h>
#include <joystick.h>
#include <appset.h>

/* Declared before the rest, as in a header: this puts them in an earlier symbol block (BSS order). */
extern float one_over_game_delta_time;
extern float game_delta_time;

#define NUMBER_OF_FIXED_FRAME_RATES 40
#define DEFAULT_FRAME_RATE_INDEX 11	/* 95 fps */
#define LONGEST_FRAME 10000	/* in 0.1 ms */

extern int rigid_body_simulation_frequency;
extern float frame_time;

void set_time_acceleration(float time_accel);
void set_game_delta_time(float delta_time);
int get_fixed_frame_rate_index(void);
void set_fixed_frame_rate_index(int index);
void update_replay_delta_time(void);
int get_number_of_fixed_frame_rates(void);

int time_acceleration_unread_value = 0;
static int fixed_frame_rate_index = DEFAULT_FRAME_RATE_INDEX;
static int waited_frame_rate_index = DEFAULT_FRAME_RATE_INDEX;	/* the rate the last frame was held to */
int replay_fixed_frame_rate_index = 0;

/* The frame rates the game can step at, fastest first. Only frame_rate is written here, initialise_time_acceleration_system fills in the
   zeros. The original started at 120. Replays store an index in 6 bits. */
FIXED_FRAME_RATE fixed_frame_rates[NUMBER_OF_FIXED_FRAME_RATES] =
{
	{0, 0.0f, 0.0f, 0.0f},	// no frame rate, never picked; a replay sets it when it has no frames left
	{0, 240.0f, 0.0f, 0.0f},
	{0, 200.0f, 0.0f, 0.0f},
	{0, 180.0f, 0.0f, 0.0f},
	{0, 165.0f, 0.0f, 0.0f},
	{0, 144.0f, 0.0f, 0.0f},
	{0, 120.0f, 0.0f, 0.0f},
	{0, 115.0f, 0.0f, 0.0f},
	{0, 110.0f, 0.0f, 0.0f},
	{0, 105.0f, 0.0f, 0.0f},
	{0, 100.0f, 0.0f, 0.0f},
	{0, 95.0f, 0.0f, 0.0f},
	{0, 90.0f, 0.0f, 0.0f},
	{0, 85.0f, 0.0f, 0.0f},
	{0, 80.0f, 0.0f, 0.0f},
	{0, 75.0f, 0.0f, 0.0f},
	{0, 70.0f, 0.0f, 0.0f},
	{0, 65.0f, 0.0f, 0.0f},
	{0, 60.0f, 0.0f, 0.0f},
	{0, 55.0f, 0.0f, 0.0f},
	{0, 50.0f, 0.0f, 0.0f},
	{0, 47.5f, 0.0f, 0.0f},
	{0, 45.0f, 0.0f, 0.0f},
	{0, 42.5f, 0.0f, 0.0f},
	{0, 40.0f, 0.0f, 0.0f},
	{0, 37.5f, 0.0f, 0.0f},
	{0, 35.0f, 0.0f, 0.0f},
	{0, 32.5f, 0.0f, 0.0f},
	{0, 30.0f, 0.0f, 0.0f},
	{0, 27.5f, 0.0f, 0.0f},
	{0, 25.0f, 0.0f, 0.0f},
	{0, 22.5f, 0.0f, 0.0f},
	{0, 20.0f, 0.0f, 0.0f},
	{0, 16.666f, 0.0f, 0.0f},
	{0, 15.0f, 0.0f, 0.0f},
	{0, 12.5f, 0.0f, 0.0f},
	{0, 10.0f, 0.0f, 0.0f},
	{0, 5.0f, 0.0f, 0.0f},
	{0, 2.0f, 0.0f, 0.0f},
	{0, 1.0f, 0.0f, 0.0f},
};

float one_over_time_acceleration;
float time_acceleration;
unsigned int last_high_precision_system_timer_value;
float one_over_game_delta_time;
float game_delta_time;

// FUNCTION: 0x4f8eb0
void initialise_time_acceleration_system(void)
{
	int loop;
	int count = get_number_of_fixed_frame_rates();

	for (loop = 0; loop < count; loop++)
	{
		if (fixed_frame_rates[loop].frame_rate != 0.0f)
		{
			int iterations = ceil(rigid_body_simulation_frequency / fixed_frame_rates[loop].frame_rate);
			float delta_time;
			int ticks;

			fixed_frame_rates[loop].iterations = iterations;
			ticks = 1.0f / fixed_frame_rates[loop].frame_rate * 10000.0f;
			delta_time = ticks * 0.0001f;
			fixed_frame_rates[loop].delta_time = delta_time;
			fixed_frame_rates[loop].frame_rate = 1.0f / delta_time;
			fixed_frame_rates[loop].iteration_delta_time = delta_time / fixed_frame_rates[loop].iterations;
		}
	}
}

// FUNCTION: 0x4f8f70
void deinitialise_time_acceleration_system(void)
{
}

// FUNCTION: 0x4f8f80
void set_initial_time_acceleration(float initial_time_acceleration)
{
	replay_fixed_frame_rate_index = 0;
	fixed_frame_rate_index = DEFAULT_FRAME_RATE_INDEX;
	time_acceleration = initial_time_acceleration;
	time_acceleration_unread_value = 0;
}

// FUNCTION: 0x4f8fb0
void stop_time_acceleration_forces(void)
{
	int i;
	int count = get_gameflow_number_of_players();

	for (i = 0; i < count; i++)
	{
		memory_stub_2(i);
		add_joystick_force(i, 0.0f);
	}
}

// FUNCTION: 0x4f8fe0
void time_acceleration_events(void)
{
}

// FUNCTION: 0x4f8ff0
void zero_time_acceleration(void *ev)
{
	set_time_acceleration(0.0f);
}

// FUNCTION: 0x4f9000
void unzero_time_acceleration(void)
{
	set_time_acceleration(1.0f);
	initialise_timer();
	last_high_precision_system_timer_value = get_time_in_tenths_of_milliseconds();
}

// FUNCTION: 0x4f9020
void toggle_time_acceleration(void *ev)
{
	if (time_acceleration == 0.0f)
		unzero_time_acceleration();
	else
		zero_time_acceleration(ev);
}

// FUNCTION: 0x4f9040
void fast_forward_time_acceleration(void *ev)
{
	if (time_acceleration == 0.0f)
	{
		set_time_acceleration(0.03125f);
		initialise_timer();
	}
	else if (time_acceleration <= 1.0f)
		set_time_acceleration(time_acceleration * 2.0f);
	else
		set_time_acceleration(time_acceleration + 1.0f);
}

// FUNCTION: 0x4f90a0
void slow_mo_time_acceleration(void *ev)
{
	if (time_acceleration <= 1.0f)
		set_time_acceleration(time_acceleration * 0.5f);
	else
		set_time_acceleration(time_acceleration + -1.0f);
}

// FUNCTION: 0x4f90e0
void toggle_quarter_time_acceleration(void *ev)
{
	if (time_acceleration == 0.25f)
		set_time_acceleration(1.0f);
	else
		set_time_acceleration(0.25f);
}

// FUNCTION: 0x4f9110
void toggle_double_time_acceleration(void *ev)
{
	if (time_acceleration == 2.0f)
		set_time_acceleration(1.0f);
	else
		set_time_acceleration(2.0f);
}

// FUNCTION: 0x4f9140
void set_time_acceleration(float time_accel)
{
	float t = time_accel < 0.0f ? 0.0f : time_accel > 100.0f ? 100.0f : time_accel;

	time_acceleration = t;
	if (t == 0.0f)
	{
		one_over_time_acceleration = 0.0f;
		set_game_delta_time(0.0f);
		stop_time_acceleration_forces();
		set_rigid_body_delta_time(0.0f);
	}
	else
	{
		one_over_time_acceleration = 1.0f / t;
		set_game_delta_time(frame_time);
		set_rigid_body_delta_time(1.0f / rigid_body_simulation_frequency);
		time_acceleration_events();
	}
}

// FUNCTION: 0x4f91f0
int calculate_fixed_frame_rate_index(float delta_time)
{
	float frame_rate = 1.0f;
	float nearest_frame_rate_difference;
	int loop;
	int nearest_frame_rate_index;
	int found;
	int limit = application_settings.maximum_frame_rate;

	if (get_display_refresh_rate() && get_display_refresh_rate() < limit)
		limit = get_display_refresh_rate();
	if (delta_time != 0.0f)
		frame_rate = 1.0f / delta_time;
	nearest_frame_rate_index = -1;
	nearest_frame_rate_difference = 64000.0f;
	found = 0;

	for (loop = 1; loop < NUMBER_OF_FIXED_FRAME_RATES; loop++)
	{
		int allowable_frame_rate = fixed_frame_rates[loop].frame_rate <= limit * 1.02f;	/* 180 is really 181.8 */
		float frame_rate_difference = (float)fabs(fixed_frame_rates[loop].frame_rate - frame_rate);

		if (frame_rate < fixed_frame_rates[loop].frame_rate && loop < NUMBER_OF_FIXED_FRAME_RATES - 1
			&& (float)fabs(fixed_frame_rates[loop].frame_rate - fixed_frame_rates[loop + 1].frame_rate) * 0.05f < frame_rate_difference)
			continue;
		if (allowable_frame_rate)
		{
			if (nearest_frame_rate_index == -1 || frame_rate_difference < nearest_frame_rate_difference)
			{
				nearest_frame_rate_difference = frame_rate_difference;
				nearest_frame_rate_index = loop;
				found = 1;
			}
		}
	}

	if (found)
		return nearest_frame_rate_index;
#line 598 "\fr3\source\misc\timeaccl.c"
	set_error_location(__FILE__, __LINE__, 0); error_printf("TIMEACCL: Error matching frame rate %f", frame_rate);
	return 0;
}

// FUNCTION: 0x4f9350
int get_time_acceleration_loop_iterations(void)
{
	int value;

	if (time_acceleration < 1.0f && time_acceleration > 0.0f)
		value = 1;
	else
		value = time_acceleration;
	return value;
}

// FUNCTION: 0x4f93a0
void set_game_delta_time(float delta_time)
{
	game_delta_time = delta_time;
	one_over_game_delta_time = 3.4028234e38f;
	if (delta_time != 0.0f)
		one_over_game_delta_time = 1.0f / delta_time;
}

// FUNCTION: 0x4f93e0
int get_fixed_frame_rate_index(void)
{
	return fixed_frame_rate_index;
}

// FUNCTION: 0x4f93f0
void set_fixed_frame_rate_index(int index)
{
	fixed_frame_rate_index = index;
}

/* Time since the last frame in 0.1 ms. The timer starts again from 0 now and then (movies, loading), so the last frame can be in the
   future: the original's limiter never recovered from that. A long pause counts as one long frame, not as time to catch up on. */
static unsigned int get_time_since_last_frame(void)
{
	unsigned int now = get_time_in_tenths_of_milliseconds();
	int elapsed = now - last_high_precision_system_timer_value;

	if (elapsed < 1)
		elapsed = 1;
	else if (elapsed > LONGEST_FRAME)
		elapsed = LONGEST_FRAME;
	else
		return elapsed;
	last_high_precision_system_timer_value = now - elapsed;
	return elapsed;
}

// FUNCTION: 0x4f9400
void wait_for_fixed_frame_rate(int index)
{
	unsigned int ticks = fixed_frame_rates[index].delta_time * 10000.0f + 0.5f;	/* as long as the game time, or the game runs too fast */
	unsigned int elapsed = get_time_since_last_frame();

	while (elapsed < ticks)
	{
		unsigned int wait = elapsed / 100;

		if (wait > 0)
			wait--;
		Sleep(wait);
		elapsed = get_time_since_last_frame();
	}

	last_high_precision_system_timer_value += ticks;
	waited_frame_rate_index = index;
}

// FUNCTION: 0x4f9470
void reset_fixed_frame_rate_index(void)
{
	fixed_frame_rate_index = waited_frame_rate_index;
	replay_fixed_frame_rate_index = 0;
}

// FUNCTION: 0x4f9490
void game_delta_time_begin_frame(void)
{
	int index = calculate_fixed_frame_rate_index(get_time_since_last_frame() * 0.0001f);

	if (get_replay_mode() == 3)
		index = index > replay_fixed_frame_rate_index ? index : replay_fixed_frame_rate_index;
	wait_for_fixed_frame_rate(index);
	update_frame_time();
}

// FUNCTION: 0x4f9500
void game_delta_time_end_frame(void)
{
	update_replay_delta_time();
	if (time_acceleration < 1.0f)
	{
		set_game_delta_time(fixed_frame_rates[fixed_frame_rate_index].delta_time * time_acceleration);
		set_rigid_body_delta_time(fixed_frame_rates[fixed_frame_rate_index].iteration_delta_time * time_acceleration);
	}
	else
	{
		set_game_delta_time(fixed_frame_rates[fixed_frame_rate_index].delta_time);
		set_rigid_body_delta_time(fixed_frame_rates[fixed_frame_rate_index].iteration_delta_time);
	}
}

// FUNCTION: 0x4f9580
void time_acceleration_stub_4f9580(void)
{
}

// FUNCTION: 0x4f9590
void update_replay_delta_time(void)
{
	switch (get_replay_mode())
	{
		case 1:
		case 2:
			add_replay_frame_rate_index(get_fixed_frame_rate_index());
			break;
		case 3:
			if (get_replay_state() != 2)
			{
				int index = get_next_replay_frame_rate_index();

				if (index == -1 || index == 0)
				{
					set_fixed_frame_rate_index(0);
					replay->restart_playing = 1;
					set_replay_state(2);
					gameflow_unpause_race();
					notify_entity(5, get_gameplay_entity(), get_gameplay_entity());
				}
				else
				{
					set_fixed_frame_rate_index(index);
					replay_fixed_frame_rate_index = index;
				}
			}
			break;
		default:
#line 939 "\fr3\source\misc\timeaccl.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("TIMEACCL: illegal replay mode %d", replay->replay_mode);
			break;
	}
}

// FUNCTION: 0x4f9650
int get_number_of_fixed_frame_rates(void)
{
	return NUMBER_OF_FIXED_FRAME_RATES;
}
