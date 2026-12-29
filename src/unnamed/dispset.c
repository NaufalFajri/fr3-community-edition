/* The display settings of Display Options, kept in display.txt next to the exe. Without that file the resolution is the configuration
   program's, or the desktop's if that was never run. */

#include <stdio.h>
#include <string.h>
#include <appset.h>
#include <dirdraw.h>
#include <screen.h>
#include <ui_sys.h>
#include <d3dstate.h>
#include <gameloop.h>
#include <dispset.h>

#define DISPLAY_SETTINGS_FILENAME "display.txt"
#define DEFAULT_MAXIMUM_FRAME_RATE 120		/* the original's */
#define DEFAULT_ANTIALIASING ANTIALIASING_4X
#define DEFAULT_TEXTURE_FILTERING 16

extern int application_colour_depth;

static char *window_status_names[] = {"", "window", "fullscreen", "borderless"};
static char *antialiasing_names[NUMBER_OF_ANTIALIASING_SETTINGS] = {"off", "2x", "4x", "8x", "ssaa"};

/* After read_registry_settings. */
void initialise_display_settings(void)
{
	char name[16];
	int width;
	int height;
	int maximum_frame_rate;
	char antialiasing[16];
	int texture_filtering;
	FILE *file = fopen(DISPLAY_SETTINGS_FILENAME, "r");

	application_settings.window_status = DISPLAY_FULLSCREEN;
	application_settings.maximum_frame_rate = DEFAULT_MAXIMUM_FRAME_RATE;
	application_settings.antialiasing = DEFAULT_ANTIALIASING;
	application_settings.texture_filtering = DEFAULT_TEXTURE_FILTERING;
	if (file)
	{
		if (fscanf(file, "%d x %d %15s %d", &width, &height, name, &maximum_frame_rate) == 4 && width >= 640 && width <= 16384
			&& height >= 480 && height <= 16384 && maximum_frame_rate >= 30)
		{
			int i;

			application_settings.width = width;
			application_settings.height = height;
			application_settings.maximum_frame_rate = maximum_frame_rate;

			for (i = DISPLAY_WINDOWED; i <= DISPLAY_BORDERLESS; i++)
			{
				if (!stricmp(name, window_status_names[i]))
					application_settings.window_status = i;
			}
		}
		if (fscanf(file, " fps antialiasing %15s filtering %d", antialiasing, &texture_filtering) == 2)
		{
			int i;

			for (i = 0; i < NUMBER_OF_ANTIALIASING_SETTINGS; i++)
			{
				if (!stricmp(antialiasing, antialiasing_names[i]))
					application_settings.antialiasing = i;
			}

			if (texture_filtering >= 1 && texture_filtering <= 16)
				application_settings.texture_filtering = texture_filtering;
		}
		fclose(file);
	}
	if (!application_settings.width || !application_settings.height)
		get_desktop_size(&application_settings.width, &application_settings.height);
}

/* Without the file (a folder that can't be written to) the settings only last until the game is closed. */
static void write_display_settings(void)
{
	FILE *file = fopen(DISPLAY_SETTINGS_FILENAME, "w");

	if (!file)
		return;
	fprintf(file, "%d x %d %s %d fps\nantialiasing %s\nfiltering %dx\n", application_settings.width, application_settings.height,
		window_status_names[application_settings.window_status], application_settings.maximum_frame_rate,
		antialiasing_names[application_settings.antialiasing], application_settings.texture_filtering);
	fclose(file);
}

/* Not during a race: the HUD keeps the size of the screen. */
void change_display_settings(int width, int height, int window_status, int maximum_frame_rate, int antialiasing,
	int texture_filtering)
{
	int new_mode = width != application_settings.width || height != application_settings.height
		|| window_status != application_settings.window_status || antialiasing != application_settings.antialiasing;

	if (!new_mode && maximum_frame_rate == application_settings.maximum_frame_rate
		&& texture_filtering == application_settings.texture_filtering)
		return;
	application_settings.maximum_frame_rate = maximum_frame_rate;
	application_settings.antialiasing = antialiasing;
	application_settings.texture_filtering = texture_filtering;
	update_texture_anisotropy();
	if (new_mode && change_display_resolution(width, height, application_colour_depth, window_status))
	{
		application_settings.width = width;
		application_settings.height = height;
		application_settings.window_status = window_status;
		ui_set_master_viewport(0.0f, 0.0f, (float)get_screen_width(main_screen), (float)get_screen_height(main_screen));
		update_all_ui_object_positions();
	}
	write_display_settings();
	reset_gameloop();
}
