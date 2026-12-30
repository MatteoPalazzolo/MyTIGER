#include "MyGRAPHICS.h"
#include "MyLCD.h"
#include "MyGRAPHICS_surface.h"
#include <assert.h>
#include <stdio.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/*********************************
  Ops Setup
*********************************/
static void lcd_op_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color) {
    (void)target;
    MyLCD_draw_point(x, y, color);
}

static void lcd_op_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                             uint16_t w, uint16_t h, uint16_t color) {
    (void)target;
    MyLCD_draw_rect(x, y, w, h, color);
}

static void lcd_op_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                               uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride) {
    (void)target;
    MyLCD_draw_sprite(x, y, w, h, buffer, stride);
}
							   
static void lcd_op_draw_sprite_keyed(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                                     uint16_t w, uint16_t h, const uint16_t *buffer,
                                     uint16_t stride, uint16_t key_color) {
    (void)target;
    MyLCD_draw_sprite_keyed(x, y, w, h, buffer, stride, key_color);
}

static const MyGRAPHICS_ops_t s_lcd_ops = {
    .draw_point  		= lcd_op_draw_point,
    .draw_rect   		= lcd_op_draw_rect,
    .draw_sprite 		= lcd_op_draw_sprite,
	.draw_sprite_keyed  = lcd_op_draw_sprite_keyed,
};

static const MyGRAPHICS_ops_t s_surface_ops = {
    .draw_point  		= surf_op_draw_point,
    .draw_rect   		= surf_op_draw_rect,
    .draw_sprite 		= surf_op_draw_sprite,
	.draw_sprite_keyed  = surf_op_draw_sprite_keyed,
};

static const MyGRAPHICS_ops_t *get_target_ops(MyGRAPHICS_target_t target) {
    if (target == NULL || !target->is_use || target->ops == NULL) return NULL;
    switch (target->target_type) {
        case MYGRAPHICS_TARGET_LCD:
        case MYGRAPHICS_TARGET_SURFACE:
            return target->ops;
        default:
            return NULL;
    }
}

/*********************************
  Acquire, Create and Release
*********************************/
static struct ctx_target targets_buffer[MYGRAPHICS_MAX_TARGETS] = {
    (struct ctx_target){
        .target_type = MYGRAPHICS_TARGET_LCD,
        .target_data.lcd = {0},
        .width  = MYLCD_SCREEN_WIDTH,
        .height = MYLCD_SCREEN_HEIGHT,
        .ops    = &s_lcd_ops,
        .is_use = true
    },
    {0}
};

MyGRAPHICS_target_t MyGRAPHICS_target_acquire_lcd(void) {
    if (targets_buffer[0].target_data.lcd.is_locked) {
		printf("[ERROR] Trying to acquire lcd screen while locked.\n");
		return NULL;
	}
	targets_buffer[0].target_data.lcd.is_locked = true;
	
	if (!targets_buffer[0].target_data.lcd.is_init) {
        MyLCD_init();
        targets_buffer[0].target_data.lcd.is_init = true;
    }
	
	return &targets_buffer[0];
	
}

MyGRAPHICS_target_t MyGRAPHICS_target_create_surface(uint16_t *buffer, uint16_t width,
                                                     uint16_t height, uint16_t stride) {
    if (buffer == NULL || width == 0u || height == 0u || stride < width) return NULL;
    for (size_t i = 1u; i < MYGRAPHICS_MAX_TARGETS; i++) {
        if (targets_buffer[i].is_use) continue;

        targets_buffer[i] = (struct ctx_target){
            .target_type = MYGRAPHICS_TARGET_SURFACE,
            .target_data = { .surface = (MyGRAPHICS_target_surface_t){
                .buffer = buffer,
                .stride = stride
            } },
            .width  = width,
            .height = height,
            .ops    = &s_surface_ops,
            .is_use = true
        };

        return &targets_buffer[i];
    }
    return NULL;
}
													 
void MyGRAPHICS_target_release(MyGRAPHICS_target_t *targetptr) {
    if (targetptr == NULL) return;
    MyGRAPHICS_target_t target = *targetptr;
    if (target == NULL || !target->is_use) return;

    switch (target->target_type) {
        case MYGRAPHICS_TARGET_LCD:
            if (!target->target_data.lcd.is_locked) {
                printf("[WARNING] Trying to release lcd screen while NOT locked.\n");
            }
            target->target_data.lcd.is_locked = false;
            break;
        case MYGRAPHICS_TARGET_SURFACE:
            target->is_use = false;
            break;
        default:
            break;
    }
    
	*targetptr = NULL; /* set ptr to NULL to avoid use after free */
	
}

/*********************************
  Clipping Helpers
*********************************/
enum {
    CLIP_LEFT   = 1u << 0,
    CLIP_RIGHT  = 1u << 1,
    CLIP_TOP    = 1u << 2,
    CLIP_BOTTOM = 1u << 3
};

static inline uint8_t clip_outcode(int32_t x, int32_t y, int32_t w, int32_t h) {
    uint8_t code = 0u;
    if (x < 0)       code |= CLIP_LEFT;
    else if (x >= w) code |= CLIP_RIGHT;
    if (y < 0)       code |= CLIP_TOP;
    else if (y >= h) code |= CLIP_BOTTOM;
    return code;
}

static bool clip_rect_to_bounds(int32_t x, int32_t y, uint16_t w, uint16_t h,
                                int32_t bounds_w, int32_t bounds_h,
                                int32_t *out_x, int32_t *out_y,
                                uint16_t *out_w, uint16_t *out_h) {
    assert(bounds_w > 0 && bounds_h > 0);
    assert(out_x != NULL && out_y != NULL && out_w != NULL && out_h != NULL);

    if (w == 0u || h == 0u) return false;
    if (x >= bounds_w || y >= bounds_h) return false;
    if (x <= -(int32_t)w || y <= -(int32_t)h) return false;

    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t x1 = x + (int32_t)w;
    int32_t y1 = y + (int32_t)h;

    if (x1 > bounds_w) x1 = bounds_w;
    if (y1 > bounds_h) y1 = bounds_h;

    *out_x = x0;
    *out_y = y0;
    *out_w = (uint16_t)(x1 - x0);
    *out_h = (uint16_t)(y1 - y0);
    return true;
}

static bool clip_line_to_bounds(int32_t *x0, int32_t *y0,
                                int32_t *x1, int32_t *y1,
                                int32_t bounds_w, int32_t bounds_h) {
    assert(bounds_w > 0 && bounds_h > 0);
    assert(x0 != NULL && y0 != NULL && x1 != NULL && y1 != NULL);

    int32_t ax = *x0, ay = *y0;
    int32_t bx = *x1, by = *y1;

    for (uint8_t iter = 0u; iter < 8u; iter++) {
        uint8_t ca = clip_outcode(ax, ay, bounds_w, bounds_h);
        uint8_t cb = clip_outcode(bx, by, bounds_w, bounds_h);

        if ((ca | cb) == 0u) {
            *x0 = ax; *y0 = ay;
            *x1 = bx; *y1 = by;
            return true;
        }
        if ((ca & cb) != 0u) {
            return false;
        }

        uint8_t c = ca ? ca : cb;
        int32_t x = 0, y = 0;
        int32_t dx = bx - ax;
        int32_t dy = by - ay;

        if (c & CLIP_LEFT) {
            if (dx == 0) return false;
            x = 0;
            y = ay + (int32_t)(((int64_t)(0 - ax) * dy) / dx);
        } else if (c & CLIP_RIGHT) {
            if (dx == 0) return false;
            x = bounds_w - 1;
            y = ay + (int32_t)(((int64_t)(bounds_w - 1 - ax) * dy) / dx);
        } else if (c & CLIP_TOP) {
            if (dy == 0) return false;
            y = 0;
            x = ax + (int32_t)(((int64_t)(0 - ay) * dx) / dy);
        } else { /* CLIP_BOTTOM */
            if (dy == 0) return false;
            y = bounds_h - 1;
            x = ax + (int32_t)(((int64_t)(bounds_h - 1 - ay) * dx) / dy);
        }

        if (c == ca) { ax = x; ay = y; }
        else         { bx = x; by = y; }
    }

    return false;
}

/*********************************
  Public Methods
*********************************/
void MyGRAPHICS_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color) {
    const MyGRAPHICS_ops_t *ops = get_target_ops(target);
    if (ops == NULL || ops->draw_point == NULL) return;

    int32_t width  = (int32_t)target->width;
    int32_t height = (int32_t)target->height;
    if (x < 0 || y < 0 || x >= width || y >= height) return;

    ops->draw_point(target, x, y, color);
}

void MyGRAPHICS_draw_line(MyGRAPHICS_target_t target, int32_t x0, int32_t y0,
                          int32_t x1, int32_t y1, uint16_t color) {
    const MyGRAPHICS_ops_t *ops = get_target_ops(target);
    if (ops == NULL || ops->draw_point == NULL) return;

    int32_t width  = (int32_t)target->width;
    int32_t height = (int32_t)target->height;
    if (!clip_line_to_bounds(&x0, &y0, &x1, &y1, width, height)) return;

    if (ops->draw_rect != NULL) {
        if (y0 == y1) {
            int32_t left  = (x0 < x1) ? x0 : x1;
            int32_t right = (x0 < x1) ? x1 : x0;
            ops->draw_rect(target, left, y0, (uint16_t)(right - left + 1), 1u, color);
            return;
        }
        if (x0 == x1) {
            int32_t top    = (y0 < y1) ? y0 : y1;
            int32_t bottom = (y0 < y1) ? y1 : y0;
            ops->draw_rect(target, x0, top, 1u, (uint16_t)(bottom - top + 1), color);
            return;
        }
    }

    int32_t dx = (x1 >= x0) ? (x1 - x0) : (x0 - x1);
    int32_t dy = (y1 >= y0) ? (y1 - y0) : (y0 - y1);
    int32_t sx = (x0 < x1) ? 1 : -1;
    int32_t sy = (y0 < y1) ? 1 : -1;
    int32_t err = dx - dy;

    while (1) {
        ops->draw_point(target, x0, y0, color);
        if (x0 == x1 && y0 == y1) break;

        int32_t e2 = err * 2;
        if (e2 > -dy) {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y0 += sy;
        }
    }
}

void MyGRAPHICS_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                          uint16_t w, uint16_t h, uint16_t color) {
    const MyGRAPHICS_ops_t *ops = get_target_ops(target);
    if (ops == NULL || ops->draw_rect == NULL) return;

    int32_t cx, cy;
    uint16_t cw, ch;
    if (!clip_rect_to_bounds(x, y, w, h,
                              (int32_t)target->width, (int32_t)target->height,
                              &cx, &cy, &cw, &ch)) return;

    ops->draw_rect(target, cx, cy, cw, ch, color);
}

void MyGRAPHICS_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                            uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride) {
    if (buffer == NULL || w == 0u || h == 0u || stride < w) return;

    const MyGRAPHICS_ops_t *ops = get_target_ops(target);
    if (ops == NULL || ops->draw_sprite == NULL) return;

    int32_t cx, cy;
    uint16_t cw, ch;
    if (!clip_rect_to_bounds(x, y, w, h,
                              (int32_t)target->width, (int32_t)target->height,
                              &cx, &cy, &cw, &ch)) return;

    int32_t src_x = cx - x;
    int32_t src_y = cy - y;
    const uint16_t *visible_buffer = buffer + (size_t)src_y * stride + (size_t)src_x;

    ops->draw_sprite(target, cx, cy, cw, ch, visible_buffer, stride);
}
							
void MyGRAPHICS_draw_sprite_keyed(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                                  uint16_t w, uint16_t h, const uint16_t *buffer,
                                  uint16_t stride, uint16_t key_color) {
    if (buffer == NULL || w == 0u || h == 0u || stride < w) return;

    const MyGRAPHICS_ops_t *ops = get_target_ops(target);
    if (ops == NULL || ops->draw_sprite_keyed == NULL) return;

    int32_t cx, cy;
    uint16_t cw, ch;
    if (!clip_rect_to_bounds(x, y, w, h,
                              (int32_t)target->width, (int32_t)target->height,
                              &cx, &cy, &cw, &ch)) return;

    int32_t src_x = cx - x;
    int32_t src_y = cy - y;
    const uint16_t *visible_buffer = buffer + (size_t)src_y * stride + (size_t)src_x;

    ops->draw_sprite_keyed(target, cx, cy, cw, ch, visible_buffer, stride, key_color);
}

void MyGRAPHICS_clear(MyGRAPHICS_target_t target, uint16_t color) {
    const MyGRAPHICS_ops_t *ops = get_target_ops(target);
    if (ops == NULL || ops->draw_rect == NULL) return;
    if (target->width == 0u || target->height == 0u) return;

    ops->draw_rect(target, 0, 0, target->width, target->height, color);
}

void MyGRAPHICS_draw_surface(MyGRAPHICS_target_t dst, MyGRAPHICS_target_t src, int32_t x, int32_t y) {
    if (dst == NULL || src == NULL || !src->is_use) return;
    if (src->target_type != MYGRAPHICS_TARGET_SURFACE) return;

    const MyGRAPHICS_target_surface_t *surface = &src->target_data.surface;
    if (surface->buffer == NULL || src->width == 0U || src->height == 0U) return;

    MyGRAPHICS_draw_sprite(dst, x, y, src->width, src->height,
                           surface->buffer, surface->stride);
}
