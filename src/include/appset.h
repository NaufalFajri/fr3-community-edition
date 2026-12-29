/* appset.h: the application's settings, filled in by project.c from the command line and the settings file. Our name. */

#ifndef APPSET_H
#define APPSET_H

typedef struct
{
	char display_adapter_name[0x100];
	char sound_device_name[0x100];
	char network_player_name[16];
	char network_interface[16];
	int width;
	int height;
	int fullscreen;
	int window_status;				/* DISPLAY_..., dirdraw.h */
	int maximum_frame_rate;
	int antialiasing;					/* ANTIALIASING_..., dirdraw.h */
	int texture_filtering;			/* samples of the anisotropic filter, 1 to 16 */
	int display_adapter;
	int network_port;
} APPLICATION_SETTINGS;

extern APPLICATION_SETTINGS application_settings;

#endif
