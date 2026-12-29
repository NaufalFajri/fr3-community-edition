/* dispset.c: the display settings. */
#ifndef DISPSET_H
#define DISPSET_H

#define GRAPHICS_OPTION_DYNAMIC_SHADOWS 0x01
#define GRAPHICS_OPTION_ENVIRONMENT_MAPPING 0x02
#define GRAPHICS_OPTION_DEPTH_OF_FIELD 0x04
#define GRAPHICS_OPTION_HEATHAZE 0x08
#define GRAPHICS_OPTION_SPECULAR_BLOOM 0x10
#define GRAPHICS_OPTION_ALL 0x1f

extern unsigned char graphics_options;

extern void initialise_display_settings(void);
extern void change_display_settings(int width, int height, int window_status, int maximum_frame_rate, int antialiasing,
	int texture_filtering);

#endif
