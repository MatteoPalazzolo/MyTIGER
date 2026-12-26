#pragma once
#include <stdint.h>

/* INFO
 - Stride [0,+inf] con uint16_t
 - Anche se FORTEMENTE SCONSIGLIATO per motivi di prestazioni, è possibile utilizzare la trasparenza in scrittura sullo schermo.
*/

#define  MYLCD_SCREEN_WIDTH   240
#define  MYLCD_SCREEN_HEIGHT  320

void MyLCD_init(void);

void MyLCD_draw_point (int32_t x, int32_t y, uint16_t color);
void MyLCD_draw_rect  (int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color); 							
void MyLCD_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride);
void MyLCD_draw_sprite_keyed(int32_t x, int32_t y, uint16_t w, uint16_t h,
                             const uint16_t *buffer, uint16_t stride, uint16_t key_color);
 

