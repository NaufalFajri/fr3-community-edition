/* Object 44: original names and file unknown (names are addresses). */

int loading_screen_displayed = 0;

#include <dirdraw.h>
#include <frametime.h>

extern int d3d_scene_begun;

static int (*loading_screen_draw_fn)(void) = 0;
static unsigned int loading_screen_last_draw_ms = 0;
static int in_loading_screen_draw = 0;

// FUNCTION: 0x40f350
int begin_loading_screen_display(int (*fn)(void))
{
	loading_screen_draw_fn = fn;
	loading_screen_displayed = 1;
	loading_screen_last_draw_ms = get_time_in_milliseconds();
	in_loading_screen_draw = 1;
	fn();
	flip_screen();
	fn();
	flip_screen();
	in_loading_screen_draw = 0;
	return 1;
}

// FUNCTION: 0x40f380
int end_loading_screen_display(void)
{
	loading_screen_displayed = 0;
	loading_screen_draw_fn = 0;
	return 1;
}

// FUNCTION: 0x40f390
int get_loading_screen_displayed(void)
{
	return loading_screen_displayed;
}

void update_loading_screen_display(void)
{
	unsigned int now;

	if (!loading_screen_displayed || !loading_screen_draw_fn || in_loading_screen_draw || d3d_scene_begun)
		return;
	now = get_time_in_milliseconds();
	if (now - loading_screen_last_draw_ms < 16)
		return;
	loading_screen_last_draw_ms = now;
	in_loading_screen_draw = 1;
	loading_screen_draw_fn();
	flip_screen();
	in_loading_screen_draw = 0;
}
