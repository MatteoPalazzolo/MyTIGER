#pragma once
#include <stdint.h>

/* INFO
 - Per motivi di performance la trasparenza non verrà più gestita sull'LCD, è sempre preferibile gestirla con un surface in MyGRAPHICS
*/

void MyLCD_init(void);

void MyLCD_draw_point (int32_t x, int32_t y, uint16_t color);
void MyLCD_draw_rect  (int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color); 							
void MyLCD_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, int32_t stride);

uint16_t MyLCD_get_width(void);
uint16_t MyLCD_get_height(void);

// void MyLCD_DrawLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color); 						
// void MyLCD_PutChar(uint16_t x, uint16_t y, char ASCI, uint16_t charColor, uint16_t bkColor);			


