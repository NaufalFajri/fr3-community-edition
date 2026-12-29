/* dispset.c: the display settings. */
#ifndef DISPSET_H
#define DISPSET_H

extern void initialise_display_settings(void);
extern void change_display_settings(int width, int height, int window_status, int maximum_frame_rate, int antialiasing,
	int texture_filtering);

#endif
