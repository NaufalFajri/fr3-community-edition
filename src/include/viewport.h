/* The viewport of the 2D drawing in pixels (viewport.c). Header name is ours. */
#ifndef _VIEWPORT_H
#define _VIEWPORT_H

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} UI_PIXEL_VIEWPORT;

extern UI_PIXEL_VIEWPORT ui_pixel_viewport;

/* Menus and the HUD are laid out for a 4:3 screen, stretched over the whole width. While an alignment is set, what they draw gets its
   proportions back: x is scaled towards a line that stays where it is. */
extern void set_ui_alignment(float x);
extern void set_ui_alignment_centre(void);
extern void clear_ui_alignment(void);
extern float get_ui_x_scale(void);
extern float align_ui_x(float x);
extern float align_ui_edge(float x, float width);

#endif
