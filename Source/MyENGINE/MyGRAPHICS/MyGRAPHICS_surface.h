#pragma once
#include "MyGRAPHICS_internal.h"

void surf_op_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color);
void surf_op_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color);
void surf_op_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                               uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride);
void surf_op_draw_sprite_keyed(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                               uint16_t w, uint16_t h, const uint16_t *buffer,
                               uint16_t stride, uint16_t key_color);
