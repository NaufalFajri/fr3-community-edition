/* What the files of src/linux share. */
#ifndef PLATFORM_H
#define PLATFORM_H

#include <SDL3/SDL.h>

#define LINUX_MAXIMUM_MODES 512

typedef struct { int width, height, rate; } LINUX_MODE;
typedef struct { LINUX_MODE modes[LINUX_MAXIMUM_MODES]; int count; } LINUX_MODES;

extern SDL_Window *linux_window;

extern void linux_in_main_thread(void (*function)(void *), void *data);
extern const LINUX_MODES *linux_modes(void);
extern void linux_full_screen(int width, int height, int rate);
extern void linux_play_film_sound(const char *path);
extern void linux_set_film_volume(int volume);
extern const char *linux_command_line(void);
extern void linux_input_event(const SDL_Event *event);
extern int linux_create_input(void *instance, unsigned int version, const void *iid, void **object, void *outer);

#endif
