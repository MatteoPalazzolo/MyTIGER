#include "MyGRAPHICS_surface.h"
#include <assert.h>
#include <string.h>
#include <stddef.h>

void surf_op_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color)
{
    assert(target != NULL);
    MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;
    assert(surface->buffer != NULL);
    assert(x >= 0 && y >= 0 && (uint16_t)x < target->width && (uint16_t)y < target->height);

    surface->buffer[(size_t)(uint16_t)y * surface->stride + (size_t)(uint16_t)x] = color;
}

void surf_op_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                       uint16_t w, uint16_t h, uint16_t color)
{
    assert(target != NULL);
    MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;
    assert(surface->buffer != NULL && w > 0u && h > 0u);
    assert(x >= 0 && y >= 0 && (uint32_t)x + w <= target->width && (uint32_t)y + h <= target->height);

    uint16_t ux = (uint16_t)x;
    uint16_t uy = (uint16_t)y;
    uint16_t *dst = &surface->buffer[(size_t)uy * surface->stride + ux];

    for (uint16_t row = 0u; row < h; row++)
    {
        for (uint16_t col = 0u; col < w; col++)
        {
            dst[col] = color;
        }
        dst += surface->stride;
    }
}

void surf_op_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                         uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride)
{
    assert(target != NULL && buffer != NULL && w > 0u && h > 0u);
    MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;
    assert(surface->buffer != NULL);
    assert(x >= 0 && y >= 0 && (uint32_t)x + w <= target->width && (uint32_t)y + h <= target->height);

    const uint16_t *src = buffer;
    uint16_t *dst = &surface->buffer[(size_t)(uint16_t)y * surface->stride + (uint16_t)x];
    size_t row_bytes = (size_t)w * sizeof(uint16_t);

    for (uint16_t row = 0u; row < h; row++)
    {
        memcpy(dst, src, row_bytes);
        src += stride;
        dst += surface->stride;
    }
}

void surf_op_draw_sprite_keyed(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                               uint16_t w, uint16_t h, const uint16_t *buffer,
                               uint16_t stride, uint16_t key_color)
{
    assert(target != NULL && buffer != NULL && w > 0u && h > 0u);
    MyGRAPHICS_target_surface_t *surface = &target->target_data.surface;
    assert(surface->buffer != NULL);
    assert(x >= 0 && y >= 0 && (uint32_t)x + w <= target->width && (uint32_t)y + h <= target->height);

    const uint16_t *src = buffer;
    uint16_t *dst = &surface->buffer[(size_t)(uint16_t)y * surface->stride + (uint16_t)x];

    for (uint16_t row = 0u; row < h; row++) {
        for (uint16_t col = 0u; col < w; col++) {
            uint16_t color = src[col];
            if (color != key_color) {
                dst[col] = color;
            }
        }
        src += stride;
        dst += surface->stride;
    }
}