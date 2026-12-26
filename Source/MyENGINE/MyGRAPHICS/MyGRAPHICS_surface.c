#include "MyGRAPHICS_surface.h"
#include <stddef.h>
#include <stdbool.h>

/*********************************
  AI: Surface Version of Methods
*********************************/
void surf_op_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color) {
	MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;
	
    if ( x < 0 || y < 0 || x >= (int32_t)surface->width || y >= (int32_t)surface->height ) return;

    surface->buffer[(size_t)y * (size_t)surface->stride + (size_t)x] = color;
}

void surf_op_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color) {
    MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;

	int64_t x_end;
    int64_t y_end;
    int32_t x0, y0, x1, y1;
    int32_t row, col;

    if ( w == 0u || h == 0u ) return;

    x_end = (int64_t)x + (int64_t)w;
    y_end = (int64_t)y + (int64_t)h;

    x0 = (x < 0) ? 0 : x;
    y0 = (y < 0) ? 0 : y;
    x1 = (x_end > (int64_t)surface->width) ? (int32_t)surface->width : (int32_t)x_end;
    y1 = (y_end > (int64_t)surface->height) ? (int32_t)surface->height : (int32_t)y_end;

    if ( x0 >= x1 || y0 >= y1 ) return;

    for (row = y0; row < y1; row++) {
        uint16_t *row_ptr = &surface->buffer[(size_t)row * (size_t)surface->stride];
        for (col = x0; col < x1; col++) {
            row_ptr[col] = color;
        }
    }
}

void surf_op_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                         uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride) {
    MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;
		
	int64_t x_end;
    int64_t y_end;
    int32_t x0, y0, x1, y1;
    int32_t copy_w, copy_h;
    int32_t src_x, src_y;
    int32_t row, col;

    if ( buffer == NULL || w == 0u || h == 0u || stride == 0 ) return;

    x_end = (int64_t)x + (int64_t)w;
    y_end = (int64_t)y + (int64_t)h;

    x0 = (x < 0) ? 0 : x;
    y0 = (y < 0) ? 0 : y;
    x1 = (x_end > (int64_t)surface->width) ? (int32_t)surface->width : (int32_t)x_end;
    y1 = (y_end > (int64_t)surface->height) ? (int32_t)surface->height : (int32_t)y_end;

    if ( x0 >= x1 || y0 >= y1 ) return;

    copy_w = x1 - x0;
    copy_h = y1 - y0;
    src_x = x0 - x;
    src_y = y0 - y;

    for (row = 0; row < copy_h; row++) {
        const uint16_t *src_row = &buffer[(size_t)(src_y + row) * (size_t)stride];
        uint16_t *dst_row = &surface->buffer[(size_t)(y0 + row) * (size_t)surface->stride];

        for (col = 0; col < copy_w; col++) {
            uint16_t color = src_row[src_x + col];
            if ( color != MYGRAPHICS_TRANSPARENT ) {
                dst_row[x0 + col] = color;
            }
        }
    }

}
