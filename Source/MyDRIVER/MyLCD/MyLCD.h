#pragma once
#include <stdint.h>

/* INFO
 - Per motivi di performance la trasparenza non verrà più gestita sull'LCD, è sempre preferibile gestirla con un surface in MyGRAPHICS.
 - Stride [0,+inf] con uint16_t
*/

#define  MYLCD_SCREEN_WIDTH   240
#define  MYLCD_SCREEN_HEIGHT  320

void MyLCD_init(void);

void MyLCD_draw_point (int32_t x, int32_t y, uint16_t color);
void MyLCD_draw_rect  (int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color); 							
void MyLCD_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride);

uint16_t MyLCD_get_width(void);
uint16_t MyLCD_get_height(void);

 