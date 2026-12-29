/* \fr3\source\ui\ui_scrns\ui_load.c (name after the others; original path unknown): the loading screen, a full-screen picture
   with nine bars that light up one after the other. Function names from FR2 except draw_loading_screen; FR2 has no bars.
   Original range 0x4b7390-0x4b779f. */

#include <windows.h>
#include <fontsys.h>
#include <frametime.h>
#include <gamepool.h>
#include <translat.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <ui_attrs.h>
#include <colour.h>
#include <obj044.h>
#include <at428ec0.h>
#include <transit.h>
#include <3deffect.h>
#include <texgraph.h>
#include <gameobj.h>
#include <langbase.h>
#include <screen.h>
#include <viewport.h>

#define LOADING_SCREEN_MEMORY_POOL 0x46
#define NUMBER_OF_LOADING_BARS 9
#define LOADING_BAR_X 0.767187476f
#define LOADING_BAR_Y 0.212500006f
#define LOADING_FADE_DURATION 0.75f
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

UI_OBJECT *loading_screen = 0;
void *loading_screen_graphics = 0;
void *loading_screen_bar = 0;
void *loading_screen_lit_bar = 0;
void *loading_screen_background = 0;
unsigned int loading_screen_start_time = 0;
unsigned int loading_screen_minimum_time = 0;
float loading_screen_bar_value = 0.0f;
volatile int loading_screen_show_text = 1;
static unsigned int loading_screen_last_bar_ms = 0;
static float loading_screen_fade_alpha = 0.0f;
static unsigned int loading_screen_fade_last_ms = 0;

// FUNCTION: 0x4b7390
void initialise_ui_loading_screens(void)
{
	loading_screen = create_ui_object(UI_TYPE_SCREEN, ui_attr_virtual_position, 0.0, 0.0, ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_end);
}

// FUNCTION: 0x4b73d0
UI_OBJECT *get_ui_loading_screen(void)
{
	return loading_screen;
}

// FUNCTION: 0x4b73e0
void create_loading_screen_graphics(void)
{
	loading_screen_graphics = create_texture_graphic_collection(get_game_memory_pool(LOADING_SCREEN_MEMORY_POOL), "graphics\\loading\\graphics", -1, 1);
	loading_screen_background = create_game_texture_graphic_from_collection(LOADING_SCREEN_MEMORY_POOL, loading_screen_graphics, "LOAD");
	loading_screen_bar = create_game_texture_graphic_from_collection(LOADING_SCREEN_MEMORY_POOL, loading_screen_graphics, "_LOADBAR");
	loading_screen_lit_bar = create_game_texture_graphic_from_collection(LOADING_SCREEN_MEMORY_POOL, loading_screen_graphics, "_LOADBR2");
}

// FUNCTION: 0x4b7460
void destroy_loading_screen_graphics(void)
{
	destroy_texture_graphic(loading_screen_background);
	loading_screen_background = 0;
	destroy_texture_graphic(loading_screen_bar);
	loading_screen_bar = 0;
	destroy_texture_graphic(loading_screen_lit_bar);
	loading_screen_lit_bar = 0;
	destroy_texture_graphic_collection(loading_screen_graphics);
}

static int draw_loading_screen_internal(float fade_alpha)
{
	float x;
	float text_x;
	float bar_width;
	float bar_height;
	int i;
	int threshold = 179;
	RGB_COLOUR colour;
	RGB_COLOUR bg_colour;
	unsigned int now;
	float dt;

	if (!loading_screen_background || !loading_screen_bar || !loading_screen_lit_bar)
		return 0;

	if (begin_2d_rendering())
	{
		bg_colour = sys_col_white;
		bg_colour.a = (unsigned char)(255.0f * fade_alpha);
		draw_texture_graphic_virtual(0.0f, 0.0f, 1.0f, 1.0f, loading_screen_background, bg_colour);
		get_texture_graphic_source_virtual_dimensions(loading_screen_lit_bar, &bar_width, &bar_height, 1);
		x = LOADING_BAR_X;

		for (i = 0; i < NUMBER_OF_LOADING_BARS; i++)
		{
			float t;
			float alpha;
			float x2;
			float y2;
			int value;

			t = loading_screen_bar_value - (float)i * 0.05f;
			colour.r = 175;
			colour.g = 18;
			colour.b = 4;
			colour.a = (unsigned char)(255.0f * fade_alpha);
			t = t > 0 ? t : 0;
			t /= 0.9f;
			alpha = CLAMP(t, 0, 1.0f);
			value = (int)(alpha * 255.0f);
			value = 255 - value;
			x2 = x + bar_width;
			y2 = LOADING_BAR_Y + bar_height;
			if (value > threshold)
			{
				if (fade_alpha >= 0.99f)
				{
					colour.a = 255;
					draw_texture_graphic_alpha_test_virtual(x, LOADING_BAR_Y, x2, y2, 5, value, loading_screen_bar, colour);
				}
				else
				{
					colour.a = (unsigned char)((float)((255 - value) * 255 / (255 - threshold)) * fade_alpha);
					if (colour.a > 0)
						draw_texture_graphic_virtual(x, LOADING_BAR_Y, x2, y2, loading_screen_lit_bar, colour);
				}
			}
			else
			{
				colour.a = (unsigned char)((float)(value * 255 / threshold) * fade_alpha);
				draw_texture_graphic_virtual(x, LOADING_BAR_Y, x2, y2, loading_screen_lit_bar, colour);
			}
			x += bar_width;
		}

		if (loading_screen_show_text && get_font_type_loaded(2) && get_language_database_initialised())
		{
			wchar_t *text;
			float width;

			colour.r = 98;
			colour.g = 96;
			colour.b = 86;
			colour.a = (unsigned char)(255.0f * fade_alpha);
			set_font_colour(colour);
			set_font_type(2);
			text = get_text(0x2b3);
			width = get_font_string_length_virtual(text);
			text_x = 0.948436975f - width;
			set_ui_alignment((text_x + width * 0.5f) * get_screen_width(main_screen));
			draw_text_virtual(text, text_x, 0.856000006f, 0);
			clear_ui_alignment();
		}

		now = get_time_in_milliseconds();
		if (loading_screen_last_bar_ms == 0)
			dt = 0.016666668f;
		else
		{
			dt = (float)(now - loading_screen_last_bar_ms) * 0.001f;
			if (dt <= 0.0f)
				dt = 0.016666668f;
			else if (dt > 0.05f)
				dt = 0.05f;
		}
		loading_screen_last_bar_ms = now;
		loading_screen_bar_value += dt;
		if (loading_screen_bar_value > 1.35f)
			loading_screen_bar_value = -0.05f;
		end_2d_rendering();
	}
	return 1;
}

// FUNCTION: 0x4b74a0
int draw_loading_screen(void)
{
	return draw_loading_screen_internal(1.0f);
}

void start_loading_screen_fade(void)
{
	loading_screen_fade_alpha = 1.0f;
	loading_screen_fade_last_ms = get_time_in_milliseconds();
}

void draw_loading_screen_fade(void)
{
	unsigned int now;
	float dt;

	if (loading_screen_fade_alpha <= 0.0f)
		return;
	now = get_time_in_milliseconds();
	dt = (float)(now - loading_screen_fade_last_ms) * 0.001f;
	loading_screen_fade_last_ms = now;
	if (dt > 0.05f)
		dt = 0.05f;
	loading_screen_fade_alpha -= dt / LOADING_FADE_DURATION;
	if (loading_screen_fade_alpha <= 0.0f)
	{
		loading_screen_fade_alpha = 0.0f;
		return;
	}
	draw_loading_screen_internal(loading_screen_fade_alpha);
}

// FUNCTION: 0x4b7700
void start_loading_screen(float minimum_time, int show_text)
{
	loading_screen_start_time = get_time_in_milliseconds();
	loading_screen_minimum_time = (unsigned int)(minimum_time * 1000.0f);
	loading_screen_bar_value = 0.55f;
	loading_screen_last_bar_ms = 0;
	loading_screen_fade_alpha = 0.0f;
	loading_screen_show_text = show_text;
	set_transition_value(0.0f);
	invalidate_screen_copy();
	begin_loading_screen_display(draw_loading_screen);
}

// FUNCTION: 0x4b7760
void stop_loading_screen(void)
{
	if (loading_screen_minimum_time)
	{
		while (get_time_in_milliseconds() - loading_screen_start_time < loading_screen_minimum_time)
		{
			update_loading_screen_display();
			Sleep(1);
		}
	}
	end_loading_screen_display();
	start_loading_screen_fade();
}
