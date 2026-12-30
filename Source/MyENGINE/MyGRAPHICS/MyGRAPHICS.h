#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "MyLCD.h"

/* Helper da formati di colori normali a questo */
#define RGB565CONVERT(red, green, blue)\
		(uint16_t)( (( red   >> 3 ) << 11 ) | \
		(( green >> 2 ) << 5  ) | \
		( blue  >> 3 ))

#define HEX2RGB565(hex) \
    RGB565CONVERT((uint8_t)(((hex) >> 16) & 0xFF), \
                  (uint8_t)(((hex) >> 8)  & 0xFF), \
                  (uint8_t)((hex)         & 0xFF))
				  
#define RGB_HEX(hex) HEX2RGB565(hex)

/* Colori primari e comuni (RGB565 via RGB_HEX) */
#define MYGRAPHICS_COLOR_BLACK       RGB_HEX(0x000000u)
#define MYGRAPHICS_COLOR_WHITE       RGB_HEX(0xFFFFFFu)
#define MYGRAPHICS_COLOR_RED         RGB_HEX(0xFF0000u)
#define MYGRAPHICS_COLOR_GREEN       RGB_HEX(0x00FF00u)
#define MYGRAPHICS_COLOR_BLUE        RGB_HEX(0x0000FFu)
#define MYGRAPHICS_COLOR_YELLOW      RGB_HEX(0xFFFF00u)
#define MYGRAPHICS_COLOR_CYAN        RGB_HEX(0x00FFFFu)
#define MYGRAPHICS_COLOR_MAGENTA     RGB_HEX(0xFF00FFu)

typedef uint16_t MyGRAPHICS_palette_t[16];

#define MYGRAPHICS_MAX_TARGETS 8
typedef struct ctx_target *MyGRAPHICS_target_t;

/* lifecycle */
MyGRAPHICS_target_t MyGRAPHICS_target_acquire_lcd(void);

MyGRAPHICS_target_t MyGRAPHICS_target_create_surface(uint16_t *buffer, uint16_t width, uint16_t height, uint16_t stride);

void MyGRAPHICS_target_release(MyGRAPHICS_target_t *target); /* valido per entrambe */

/* primitives */
void MyGRAPHICS_draw_point(MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color);

void MyGRAPHICS_draw_rect(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                          uint16_t w, uint16_t h, uint16_t color);
void MyGRAPHICS_draw_sprite(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                            uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride);
void MyGRAPHICS_draw_sprite_keyed(MyGRAPHICS_target_t target, int32_t x, int32_t y,
                                  uint16_t w, uint16_t h, const uint16_t *buffer,
                                  uint16_t stride, uint16_t key_color);

/* derived */
void MyGRAPHICS_draw_line(MyGRAPHICS_target_t target, int32_t x0, int32_t y0,
                          int32_t x1, int32_t y1, uint16_t color);
void MyGRAPHICS_draw_surface(MyGRAPHICS_target_t dst, MyGRAPHICS_target_t src, int32_t x, int32_t y);

void MyGRAPHICS_clear(MyGRAPHICS_target_t target, uint16_t color);

