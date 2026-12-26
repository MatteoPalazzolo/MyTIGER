#include "MyGRAPHICS.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include "MyLCD.h"
#include "MyGRAPHICS_surface.h"

/*********************************
  Ops Setup
*********************************/
static void lcd_op_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color) {
    (void)target;
    MyLCD_draw_point(x, y, color);
}

static void lcd_op_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color) {
    (void)target;
    MyLCD_draw_rect(x, y, w, h, color);
}

static void lcd_op_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                               uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride) {
    (void)target;
    MyLCD_draw_sprite(x, y, w, h, buffer, stride);
}

static const MyGRAPHICS_ops_t s_lcd_ops = {
    .draw_point  = lcd_op_draw_point,
    .draw_rect   = lcd_op_draw_rect,
    .draw_sprite = lcd_op_draw_sprite,
};

static const MyGRAPHICS_ops_t s_surface_ops = {
    .draw_point  = surf_op_draw_point,
    .draw_rect   = surf_op_draw_rect,
    .draw_sprite = surf_op_draw_sprite,
};

static const MyGRAPHICS_ops_t *get_target_ops(MyGRAPHICS_target_t target) {
    if ( target == NULL || !target->is_use || target->ops == NULL ) return NULL;
    switch (target->target_type) {
        case MYGRAPHICS_TARGET_LCD:
        case MYGRAPHICS_TARGET_SURFACE:
            return target->ops;
        default:
            return NULL;
    }
}

static bool get_target_bounds(MyGRAPHICS_target_t target, int32_t *width, int32_t *height) {
    if ( target == NULL || !target->is_use ) return false;
    switch (target->target_type) {
        case MYGRAPHICS_TARGET_LCD:
            *width  = (int32_t)MyLCD_get_width();
            *height = (int32_t)MyLCD_get_height();
            return true;
        case MYGRAPHICS_TARGET_SURFACE:
            *width  = (int32_t)target->target_data.surface.width;
            *height = (int32_t)target->target_data.surface.height;
            return true;
        default:
            return false;
    }
}

/*********************************
  Acquire, Create and Release
*********************************/
static struct ctx_target targets_buffer[MYGRAPHICS_MAX_TARGETS] = {
	(struct ctx_target){
		.target_type = MYGRAPHICS_TARGET_LCD,
		.target_data = { .lcd = (MyGRAPHICS_target_lcd_t){0} },
		.ops = &s_lcd_ops,
		.is_use = true
	},
	{0}
};

static bool s_screen_is_init = false;
MyGRAPHICS_target_t MyGRAPHICS_target_acquire_lcd(void) {
	if (!s_screen_is_init) {
		MyLCD_init();
		s_screen_is_init = true;
	}
	return &targets_buffer[0];
}

MyGRAPHICS_target_t MyGRAPHICS_target_create_surface(uint16_t *buffer, uint16_t width, uint16_t height, int32_t stride) {
	if ( buffer == NULL || width == 0 || height == 0 || stride < (int32_t)width ) return NULL;
	for (size_t i = 1; i < MYGRAPHICS_MAX_TARGETS; i++) {
		if (targets_buffer[i].is_use) continue;

		targets_buffer[i] = (struct ctx_target){
			.target_type = MYGRAPHICS_TARGET_SURFACE,
			.target_data = { .surface = (MyGRAPHICS_target_surface_t){
				.buffer = buffer,
				.width  = width,
				.height = height,
				.stride = stride
			} },
			.ops = &s_surface_ops,
			.is_use = true
		};

		return &targets_buffer[i];
	}
	return NULL;
}

void MyGRAPHICS_release_target(MyGRAPHICS_target_t target) {
	if ( target == NULL || !target->is_use ) return;
	switch (target->target_type) {
		case MYGRAPHICS_TARGET_LCD:
			break; /* no-op: risorsa hardware permanente */
		case MYGRAPHICS_TARGET_SURFACE:
			target->is_use = false;
			break;
	}
}

/*********************************
  AI: Clipping Helpers
*********************************/
static bool clip_rect_to_bounds(int32_t x, int32_t y, int32_t w, int32_t h,
                                int32_t bounds_w, int32_t bounds_h,
                                int32_t *out_x, int32_t *out_y,
                                int32_t *out_w, int32_t *out_h) {
    int64_t x_end;
    int64_t y_end;
    int32_t x0, y0, x1, y1;

    if ( w <= 0 || h <= 0 || bounds_w <= 0 || bounds_h <= 0 ) return false;

    x_end = (int64_t)x + (int64_t)w;
    y_end = (int64_t)y + (int64_t)h;

    x0 = (x < 0) ? 0 : x;
    y0 = (y < 0) ? 0 : y;
    x1 = (x_end > (int64_t)bounds_w) ? bounds_w : (int32_t)x_end;
    y1 = (y_end > (int64_t)bounds_h) ? bounds_h : (int32_t)y_end;

    if ( x0 >= x1 || y0 >= y1 ) return false;

    *out_x = x0;
    *out_y = y0;
    *out_w = x1 - x0;
    *out_h = y1 - y0;
    return true;
}

#define MYGRAPHICS_CLIP_LEFT   0x01u
#define MYGRAPHICS_CLIP_RIGHT  0x02u
#define MYGRAPHICS_CLIP_TOP    0x04u
#define MYGRAPHICS_CLIP_BOTTOM 0x08u

static uint8_t line_outcode(int32_t x, int32_t y, int32_t bounds_w, int32_t bounds_h) {
    uint8_t code = 0u;
    if ( x < 0 ) code |= MYGRAPHICS_CLIP_LEFT;
    else if ( x >= bounds_w ) code |= MYGRAPHICS_CLIP_RIGHT;
    if ( y < 0 ) code |= MYGRAPHICS_CLIP_TOP;
    else if ( y >= bounds_h ) code |= MYGRAPHICS_CLIP_BOTTOM;
    return code;
}

static bool clip_line_endpoint(int32_t *x, int32_t *y,
                               int32_t other_x, int32_t other_y,
                               uint8_t code,
                               int32_t bounds_w, int32_t bounds_h) {
    int32_t nx = *x;
    int32_t ny = *y;
    int32_t edge;
    int64_t den;
    int64_t num;

    if ( code & MYGRAPHICS_CLIP_LEFT ) {
        edge = 0;
        den = (int64_t)nx - (int64_t)other_x;
        if ( den == 0 ) return false;
        num = ((int64_t)ny - (int64_t)other_y) * ((int64_t)edge - (int64_t)other_x);
        ny = (int32_t)((int64_t)other_y + num / den);
        nx = edge;
    } else if ( code & MYGRAPHICS_CLIP_RIGHT ) {
        edge = bounds_w - 1;
        den = (int64_t)nx - (int64_t)other_x;
        if ( den == 0 ) return false;
        num = ((int64_t)ny - (int64_t)other_y) * ((int64_t)edge - (int64_t)other_x);
        ny = (int32_t)((int64_t)other_y + num / den);
        nx = edge;
    } else if ( code & MYGRAPHICS_CLIP_TOP ) {
        edge = 0;
        den = (int64_t)ny - (int64_t)other_y;
        if ( den == 0 ) return false;
        num = ((int64_t)nx - (int64_t)other_x) * ((int64_t)edge - (int64_t)other_y);
        nx = (int32_t)((int64_t)other_x + num / den);
        ny = edge;
    } else if ( code & MYGRAPHICS_CLIP_BOTTOM ) {
        edge = bounds_h - 1;
        den = (int64_t)ny - (int64_t)other_y;
        if ( den == 0 ) return false;
        num = ((int64_t)nx - (int64_t)other_x) * ((int64_t)edge - (int64_t)other_y);
        nx = (int32_t)((int64_t)other_x + num / den);
        ny = edge;
    } else {
        return true;
    }

    *x = nx;
    *y = ny;
    return true;
}

static bool clip_line_to_bounds(int32_t *x0, int32_t *y0,
                                int32_t *x1, int32_t *y1,
                                int32_t bounds_w, int32_t bounds_h) {
    int guard;

    if ( bounds_w <= 0 || bounds_h <= 0 ) return false;

    for (guard = 0; guard < 8; guard++) {
        uint8_t c0 = line_outcode(*x0, *y0, bounds_w, bounds_h);
        uint8_t c1 = line_outcode(*x1, *y1, bounds_w, bounds_h);

        if ( (c0 | c1) == 0u ) return true;
        if ( (c0 & c1) != 0u ) return false;

        if ( c0 != 0u ) {
            if ( !clip_line_endpoint(x0, y0, *x1, *y1, c0, bounds_w, bounds_h) ) return false;
        } else {
            if ( !clip_line_endpoint(x1, y1, *x0, *y0, c1, bounds_w, bounds_h) ) return false;
        }
    }

    return false;
}

/*********************************
  AI: Methods
*********************************/
void MyGRAPHICS_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color) {
	if ( color == MYGRAPHICS_TRANSPARENT ) return;
	
    const MyGRAPHICS_ops_t *ops;
    int32_t width, height;

    ops = get_target_ops(target);
    if ( ops == NULL || ops->draw_point == NULL ) return;
    if ( !get_target_bounds(target, &width, &height) ) return;

    if ( x < 0 || y < 0 || x >= width || y >= height ) return;

    ops->draw_point(target, x, y, color);
}

void MyGRAPHICS_draw_line(MyGRAPHICS_target_t target, int32_t x0, int32_t y0,
                          int32_t x1, int32_t y1, uint16_t color) {
    const MyGRAPHICS_ops_t *ops;
    int32_t width, height;
    int32_t dx, dy, sx, sy;
    int32_t err;

    if ( color == MYGRAPHICS_TRANSPARENT ) return;

    ops = get_target_ops(target);
    if ( ops == NULL || ops->draw_point == NULL ) return;
    if ( !get_target_bounds(target, &width, &height) ) return;

    if ( !clip_line_to_bounds(&x0, &y0, &x1, &y1, width, height) ) return;

    /* Linea orizzontale: usa il riempimento rettangolare del target */
    if ( y0 == y1 && ops->draw_rect != NULL ) {
        int32_t left  = (x0 < x1) ? x0 : x1;
        int32_t right = (x0 < x1) ? x1 : x0;
        ops->draw_rect(target, left, y0, (uint16_t)(right - left + 1), 1u, color);
        return;
    }

    /* Bresenham per tutti gli ottanti */
    dx = (x1 >= x0) ? (x1 - x0) : (x0 - x1);
    dy = (y1 >= y0) ? (y1 - y0) : (y0 - y1);
    sx = (x0 < x1) ? 1 : -1;
    sy = (y0 < y1) ? 1 : -1;
    err = dx - dy;

    while (1) {
        ops->draw_point(target, x0, y0, color);
        if ( x0 == x1 && y0 == y1 ) break;

        {
            int32_t e2 = err * 2;
            if ( e2 > -dy ) {
                err -= dy;
                x0 += sx;
            }
            if ( e2 < dx ) {
                err += dx;
                y0 += sy;
            }
        }
    }
}

void MyGRAPHICS_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                          uint16_t w, uint16_t h, uint16_t color) {
    const MyGRAPHICS_ops_t *ops;
    int32_t width, height;
    int32_t cx, cy, cw, ch;

    if ( color == MYGRAPHICS_TRANSPARENT ) return;

    ops = get_target_ops(target);
    if ( ops == NULL || ops->draw_rect == NULL ) return;
    if ( !get_target_bounds(target, &width, &height) ) return;

    if ( !clip_rect_to_bounds(x, y, (int32_t)w, (int32_t)h,
                              width, height, &cx, &cy, &cw, &ch) ) return;

    ops->draw_rect(target, cx, cy, (uint16_t)cw, (uint16_t)ch, color);
}

void MyGRAPHICS_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                            uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride) {
    const MyGRAPHICS_ops_t *ops;
    int32_t width, height;
    int32_t cx, cy, cw, ch;
    int32_t src_x, src_y;
    const uint16_t *visible_buffer;

    if ( buffer == NULL || w == 0u || h == 0u || stride < (int32_t)w ) return;

    ops = get_target_ops(target);
    if ( ops == NULL || ops->draw_sprite == NULL ) return;
    if ( !get_target_bounds(target, &width, &height) ) return;

    if ( !clip_rect_to_bounds(x, y, (int32_t)w, (int32_t)h,
                              width, height, &cx, &cy, &cw, &ch) ) return;

    src_x = cx - x;
    src_y = cy - y;
    visible_buffer = buffer + (size_t)src_y * (size_t)stride + (size_t)src_x;

    ops->draw_sprite(target, cx, cy, (uint16_t)cw, (uint16_t)ch, visible_buffer, stride);
}
