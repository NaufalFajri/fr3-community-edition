/* Object 69 (file name unknown): the UI viewport that drawing is clipped to, kept as floats and as whole pixels. FR2 has
   ui_set_viewport/ui_get_clip_area with static floats in its UI file; FR3 keeps them in a file of their own. Names ours. */

#include <rgb.h>
#include <fpu.h>
#include <ui_sys.h>
#include <vertex.h>
#include <viewport.h>
#include <screen.h>

#define SCREEN_WIDE_PART 0.2f
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Indexed by the sign of a distance to the edge: -1 is outside. */
int left_clip_bit_array[2] = {OUTCODE_XMIN, 0};
int right_clip_bit_array[2] = {OUTCODE_XMAX, 0};
int top_clip_bit_array[2] = {OUTCODE_YMIN, 0};
int bottom_clip_bit_array[2] = {OUTCODE_YMAX, 0};

UI_VIEWPORT ui_viewport;
UI_PIXEL_VIEWPORT ui_pixel_viewport;

static float ui_alignment_x;
static float ui_x_scale = 1.0f;

/* The part of the screen's width that a 4:3 picture takes; 1 on screens that aren't wider */
float get_ui_x_scale(void)
{
	float aspect = (float)get_screen_width(main_screen) / (float)get_screen_height(main_screen);

	return aspect > 4.0f / 3.0f ? 4.0f / 3.0f / aspect : 1.0f;
}

void set_ui_alignment(float x)
{
	ui_alignment_x = x;
	ui_x_scale = get_ui_x_scale();
}

void set_ui_alignment_centre(void)
{
	set_ui_alignment(get_screen_width(main_screen) * 0.5f);
}

void clear_ui_alignment(void)
{
	ui_x_scale = 1.0f;
}

float align_ui_x(float x)
{
	if (ui_x_scale == 1.0f)
		return x;
	return ui_alignment_x + (x - ui_alignment_x) * ui_x_scale;
}

/* An edge of something of this width: backgrounds and bars that reach the side of the screen still do. */
float align_ui_edge(float x, float width)
{
	float screen_width = get_screen_width(main_screen);
	float aligned = align_ui_x(x);

	if (width < 0.0f)
		width = -width;
	if (width < screen_width * SCREEN_WIDE_PART)
		return aligned;
	if (x <= 1.0f)
		return MIN(aligned, 0.0f);
	if (x >= screen_width - 1.0f)
		return MAX(aligned, screen_width);
	return aligned;
}

// FUNCTION: 0x425740
void get_ui_viewport(UI_VIEWPORT *viewport)
{
	viewport->x1 = ui_viewport.x1;
	viewport->x2 = ui_viewport.x2;
	viewport->y1 = ui_viewport.y1;
	viewport->y2 = ui_viewport.y2;
}

// FUNCTION: 0x425770
void set_ui_viewport(float x1, float y1, float x2, float y2)
{
	float width = x2 - x1;

	x1 = align_ui_edge(x1, width);
	x2 = align_ui_edge(x2, width);
	ui_viewport.x1 = x1;
	ui_viewport.x2 = x2;
	ui_viewport.y1 = y1;
	ui_viewport.y2 = y2;
	float_to_int(x1, &ui_pixel_viewport.x1);
	float_to_int(x2, &ui_pixel_viewport.x2);
	float_to_int(y1, &ui_pixel_viewport.y1);
	float_to_int(y2, &ui_pixel_viewport.y2);
}

// FUNCTION: 0x4257d0
void set_ui_master_viewport(float x1, float y1, float x2, float y2)
{
	ui_viewport.x1 = x1;
	ui_viewport.x2 = x2;
	ui_viewport.y1 = y1;
	ui_viewport.y2 = y2;
	float_to_int(x1, &ui_pixel_viewport.x1);
	float_to_int(x2, &ui_pixel_viewport.x2);
	float_to_int(y1, &ui_pixel_viewport.y1);
	float_to_int(y2, &ui_pixel_viewport.y2);
}

// FUNCTION: 0x425830
void set_ui_viewport_with_offset(float x1, float y1, float x2, float y2, float x_offset, float y_offset)
{
	ui_viewport.x1 = x1;
	ui_viewport.x2 = x2;
	ui_viewport.y1 = y1;
	ui_viewport.y2 = y2;
	float_to_int(x1, &ui_pixel_viewport.x1);
	float_to_int(x2, &ui_pixel_viewport.x2);
	float_to_int(y1, &ui_pixel_viewport.y1);
	float_to_int(y2, &ui_pixel_viewport.y2);
}

// FUNCTION: 0x425890
void fill_ui_viewport(RGB_COLOUR colour)
{
	fill_rectangle(ui_pixel_viewport.x1, ui_pixel_viewport.y1, ui_pixel_viewport.x2, ui_pixel_viewport.y2, colour);
}

// FUNCTION: 0x4258c0
int get_ui_viewport_outcode(float x, float y)
{
	float right = ui_viewport.x2 - x;
	float left = x - ui_viewport.x1;
	float bottom = ui_viewport.y2 - y;
	float top = y - ui_viewport.y1;
	unsigned int ileft = *(unsigned int *)&left;
	unsigned int itop = *(unsigned int *)&top;
	unsigned int iright = *(unsigned int *)&right;
	unsigned int ibottom = *(unsigned int *)&bottom;

	ileft >>= 31;
	itop = (itop & 0x80000000) >> 30;
	ileft &= 1;
	iright >>= 29;
	ibottom = (ibottom & 0x80000000) >> 28;
	iright &= 4;
	ileft |= itop;
	iright |= ibottom;
	return ileft | iright;
}
