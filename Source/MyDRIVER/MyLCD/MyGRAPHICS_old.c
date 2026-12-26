#if 000
#include "MyGRAPHICS.h"
#include "AsciiLib.h"
#include "MyLCD.h"
#include <stddef.h>
#include <stdbool.h>

#define MYGRAPHICS_CHAR_W  8u
#define MYGRAPHICS_CHAR_H  16u


/* --- Helper di clipping ---
 * Tutta la geometria in ingresso è int32_t (posizioni negative ammesse).
 * Le primitive disegnano l'intersezione con lo schermo [0, MAX_X) x [0, MAX_Y). */

static inline bool ui_clip_rect(int32_t x, int32_t y, int32_t w, int32_t h,
                                int32_t *out_x, int32_t *out_y,
                                int32_t *out_w, int32_t *out_h)
{
    if (w <= 0 || h <= 0)
    {
        return false;
    }

    int32_t x1 = (x > INT32_MAX - w) ? INT32_MAX : (x + w);
    int32_t y1 = (y > INT32_MAX - h) ? INT32_MAX : (y + h);

    int32_t x0 = (x < 0) ? 0 : x;
    int32_t y0 = (y < 0) ? 0 : y;
    int32_t cx1 = (x1 > (int32_t)MAX_X) ? (int32_t)MAX_X : x1;
    int32_t cy1 = (y1 > (int32_t)MAX_Y) ? (int32_t)MAX_Y : y1;

    if (x0 >= cx1 || y0 >= cy1)
    {
        return false;
    }

    *out_x = x0;
    *out_y = y0;
    *out_w = cx1 - x0;
    *out_h = cy1 - y0;
    return true;
}

/* --- Clipping linea (Cohen-Sutherland) --- */

#define MYGRAPHICS_OUT_LEFT   0x01u
#define MYGRAPHICS_OUT_RIGHT  0x02u
#define MYGRAPHICS_OUT_TOP    0x04u
#define MYGRAPHICS_OUT_BOTTOM 0x08u

static uint8_t ui_line_outcode(int32_t x, int32_t y)
{
    uint8_t code = 0u;
    if (x < 0) code |= MYGRAPHICS_OUT_LEFT;
    else if (x >= (int32_t)MAX_X) code |= MYGRAPHICS_OUT_RIGHT;
    if (y < 0) code |= MYGRAPHICS_OUT_TOP;
    else if (y >= (int32_t)MAX_Y) code |= MYGRAPHICS_OUT_BOTTOM;
    return code;
}

static void ui_clip_line_endpoint(int32_t *x, int32_t *y,
                                  int32_t other_x, int32_t other_y,
                                  uint8_t code)
{
    int32_t nx = *x;
    int32_t ny = *y;
    int32_t edge;

    if (code & MYGRAPHICS_OUT_LEFT)
    {
        edge = 0;
        ny = other_y + (int32_t)(((int64_t)(ny - other_y) * (edge - other_x)) / (nx - other_x));
        nx = edge;
    }
    else if (code & MYGRAPHICS_OUT_RIGHT)
    {
        edge = (int32_t)MAX_X - 1;
        ny = other_y + (int32_t)(((int64_t)(ny - other_y) * (edge - other_x)) / (nx - other_x));
        nx = edge;
    }
    else if (code & MYGRAPHICS_OUT_TOP)
    {
        edge = 0;
        nx = other_x + (int32_t)(((int64_t)(nx - other_x) * (edge - other_y)) / (ny - other_y));
        ny = edge;
    }
    else if (code & MYGRAPHICS_OUT_BOTTOM)
    {
        edge = (int32_t)MAX_Y - 1;
        nx = other_x + (int32_t)(((int64_t)(nx - other_x) * (edge - other_y)) / (ny - other_y));
        ny = edge;
    }

    *x = nx;
    *y = ny;
}

/* --- Wrapper primitive --- */

void MyGRAPHICS_init(void) {
	MyLCD_init();
}

void MyGRAPHICS_draw_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t color) {
    for (int guard = 0; guard < 8; guard++)
    {
        uint8_t c0 = ui_line_outcode(x0, y0);
        uint8_t c1 = ui_line_outcode(x1, y1);

        if ((c0 | c1) == 0u)
        {
            MyLCD_DrawLine((uint16_t)x0, (uint16_t)y0, (uint16_t)x1, (uint16_t)y1, color);
            return;
        }
        if ((c0 & c1) != 0u)
        {
            return;
        }
        if (c0 != 0u)
        {
            ui_clip_line_endpoint(&x0, &y0, x1, y1, c0);
        }
        else
        {
            ui_clip_line_endpoint(&x1, &y1, x0, y0, c1);
        }
    }
}

void MyGRAPHICS_draw_rect(int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color) {
    int32_t cx, cy, cw, ch;
    if (!ui_clip_rect(x, y, (int32_t)w, (int32_t)h, &cx, &cy, &cw, &ch))
    {
        return;
    }
    MyLCD_draw_rect((uint16_t)cx, (uint16_t)cy, (uint16_t)cw, (uint16_t)ch, color);
}

void MyGRAPHICS_draw_point(int32_t x, int32_t y, uint16_t color) {
    if (x < 0 || y < 0 || x >= (int32_t)MAX_X || y >= (int32_t)MAX_Y)
    {
        return;
    }
    MyLCD_draw_point((uint16_t)x, (uint16_t)y, color);
}

void MyGRAPHICS_draw_sprite(int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer_ptr) {
    int32_t cx, cy, cw, ch;

    if (buffer_ptr == NULL || w == 0u || h == 0u)
    {
        return;
    }

    if (!ui_clip_rect(x, y, (int32_t)w, (int32_t)h, &cx, &cy, &cw, &ch))
    {
        return;
    }

    uint32_t src_x = (uint32_t)(cx - x);
    uint32_t src_y = (uint32_t)(cy - y);
    const uint16_t *visible_ptr = buffer_ptr + (size_t)src_y * w + src_x;

    MyLCD_draw_sprite((uint16_t)cx, (uint16_t)cy, (uint16_t)cw, (uint16_t)ch,
                   visible_ptr, w);
}

void MyGRAPHICS_clear_screen(uint16_t color) {
	MyLCD_draw_rect(0, 0, MAX_X, MAX_Y, color);
}


/* --- Testo --- */

static void ui_draw_char_clipped(int32_t x, int32_t y, char ch,
                                 uint16_t color, uint16_t bkColor,
                                 int32_t min_x, int32_t min_y,
                                 int32_t max_x, int32_t max_y);

void MyGRAPHICS_put_char(int32_t x, int32_t y, char ascii, uint16_t charColor, uint16_t bkColor) {
    ui_draw_char_clipped(x, y, ascii, charColor, bkColor,
                         0, 0, (int32_t)MAX_X, (int32_t)MAX_Y);
}

/* Disegna un singolo glifo 8x16 clippato dentro [min_x, max_x) x [min_y, max_y)
 * e clampato su [0, MAX_X) x [0, MAX_Y), rispettando MYGRAPHICS_TRANSPARENT. */
static void ui_draw_char_clipped(int32_t x, int32_t y, char ch,
                                 uint16_t color, uint16_t bkColor,
                                 int32_t min_x, int32_t min_y,
                                 int32_t max_x, int32_t max_y)
{
    uint8_t buffer[MYGRAPHICS_CHAR_H];
    uint16_t row, col;

    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x > (int32_t)MAX_X) max_x = (int32_t)MAX_X;
    if (max_y > (int32_t)MAX_Y) max_y = (int32_t)MAX_Y;

    if (min_x >= max_x || min_y >= max_y)
    {
        return;
    }

    if (color == MYGRAPHICS_TRANSPARENT && bkColor == MYGRAPHICS_TRANSPARENT)
    {
        return;
    }

    /* Rigetto rapido se l'intero glifo è fuori dal rettangolo di clip */
    if (x + (int32_t)MYGRAPHICS_CHAR_W <= min_x || x >= max_x ||
        y + (int32_t)MYGRAPHICS_CHAR_H <= min_y || y >= max_y)
    {
        return;
    }

    /* Fast-path: glifo interamente visibile e colori opachi */
    if (bkColor != MYGRAPHICS_TRANSPARENT && color != MYGRAPHICS_TRANSPARENT &&
        x >= min_x && y >= min_y &&
        x + (int32_t)MYGRAPHICS_CHAR_W <= max_x &&
        y + (int32_t)MYGRAPHICS_CHAR_H <= max_y)
    {
        MyLCD_PutChar((uint16_t)x, (uint16_t)y, (uint8_t)ch, color, bkColor);
        return;
    }

    GetASCIICode(buffer, (uint8_t)ch);

    for (row = 0u; row < MYGRAPHICS_CHAR_H; row++)
    {
        int32_t py = y + (int32_t)row;
        if (py < min_y)
        {
            continue;
        }
        if (py >= max_y)
        {
            break;
        }

        for (col = 0u; col < MYGRAPHICS_CHAR_W; col++)
        {
            int32_t px = x + (int32_t)col;
            uint8_t bit_set;

            if (px < min_x)
            {
                continue;
            }
            if (px >= max_x)
            {
                break;
            }

            bit_set = (buffer[row] & (uint8_t)(0x80u >> col)) != 0u;

            if (bit_set)
            {
                if (color != MYGRAPHICS_TRANSPARENT)
                {
                    MyLCD_draw_point((uint16_t)px, (uint16_t)py, color);
                }
            }
            else
            {
                if (bkColor != MYGRAPHICS_TRANSPARENT)
                {
                    MyLCD_draw_point((uint16_t)px, (uint16_t)py, bkColor);
                }
            }
        }
    }
}

static void ui_draw_char_screen(int32_t x, int32_t y, char ch,
                                uint16_t color, uint16_t bkColor)
{
    ui_draw_char_clipped(x, y, ch, color, bkColor,
                         0, 0, (int32_t)MAX_X, (int32_t)MAX_Y);
}

static uint16_t ui_strlen_u16(const char *str)
{
    uint16_t len = 0u;
    if (str == NULL)
    {
        return 0u;
    }
    while (str[len] != '\0')
    {
        len++;
    }
    return len;
}

void MyGRAPHICS_draw_text_wrap(int32_t x, int32_t y, const char *str,
             uint16_t color, uint16_t bkColor)
{
    int32_t cur_x = x;
    int32_t cur_y = y;

    if (str == NULL || str[0] == '\0')
    {
        return;
    }

    while (*str != '\0')
    {
        ui_draw_char_screen(cur_x, cur_y, *str, color, bkColor);

        if (cur_x + (int32_t)MYGRAPHICS_CHAR_W < (int32_t)MAX_X)
        {
            cur_x += (int32_t)MYGRAPHICS_CHAR_W;
        }
        else if (cur_y + (int32_t)MYGRAPHICS_CHAR_H < (int32_t)MAX_Y)
        {
            cur_x = 0;
            cur_y += (int32_t)MYGRAPHICS_CHAR_H;
        }
        else
        {
            cur_x = 0;
            cur_y = 0;
        }

        str++;
    }
}

/* Testo con limite rettangolare (box_x, box_y, box_w, box_h):
 * - evita l'a capo automatico e clippa/ferma sui bordi del box */
void MyGRAPHICS_draw_text_bound(int32_t box_x, int32_t box_y, uint16_t box_w, uint16_t box_h,
                  const char *str, uint16_t color, uint16_t bkColor,
                  MyGRAPHICS_char_clip_mode_t clip_mode)
{
    int32_t box_left, box_top, box_right, box_bottom;
    int32_t clip_w, clip_h;
    int32_t cur_x;

    if (str == NULL || str[0] == '\0' || box_w == 0u || box_h == 0u)
    {
        return;
    }

    if (!ui_clip_rect(box_x, box_y, (int32_t)box_w, (int32_t)box_h,
                      &box_left, &box_top, &clip_w, &clip_h))
    {
        return;
    }
    box_right  = box_left + clip_w;
    box_bottom = box_top + clip_h;

    if (clip_mode == MYGRAPHICS_CHAR_CLIP_WHOLE)
    {
        /* L'altezza del glifo (16 px) deve entrare per intero nel box visibile */
        if (box_top + (int32_t)MYGRAPHICS_CHAR_H > box_bottom)
        {
            return;
        }

        cur_x = box_left;
        while (*str != '\0')
        {
            if (cur_x + (int32_t)MYGRAPHICS_CHAR_W > box_right)
            {
                break;
            }

            ui_draw_char_clipped(cur_x, box_top, *str,
                                 color, bkColor,
                                 box_left, box_top, box_right, box_bottom);
            cur_x += (int32_t)MYGRAPHICS_CHAR_W;
            str++;
        }
    }
    else /* MYGRAPHICS_CHAR_CLIP_PIXEL */
    {
        if (box_top >= box_bottom)
        {
            return;
        }

        cur_x = box_left;
        while (*str != '\0')
        {
            if (cur_x >= box_right)
            {
                break;
            }

            ui_draw_char_clipped(cur_x, box_top, *str,
                                 color, bkColor,
                                 box_left, box_top, box_right, box_bottom);
            cur_x += (int32_t)MYGRAPHICS_CHAR_W;
            str++;
        }
    }
}

void MyGRAPHICS_draw_text_box(int32_t box_x, int32_t box_y, uint16_t box_w, uint16_t box_h,
                const char *str, uint16_t color, uint16_t bkColor,
                MyGRAPHICS_align_h_t align_h, MyGRAPHICS_align_v_t align_v)
{
    int32_t box_left, box_top, eff_w, eff_h;
    uint16_t len;
    int32_t text_w;
    int32_t start_x;
    int32_t start_y;

    if (box_w == 0u || box_h == 0u)
    {
        return;
    }

    if (!ui_clip_rect(box_x, box_y, (int32_t)box_w, (int32_t)box_h,
                      &box_left, &box_top, &eff_w, &eff_h))
    {
        return;
    }

    if (bkColor != MYGRAPHICS_TRANSPARENT)
    {
        MyGRAPHICS_draw_rect(box_left, box_top, (uint16_t)eff_w, (uint16_t)eff_h, bkColor);
    }

    if (str == NULL || str[0] == '\0')
    {
        return;
    }

    len = ui_strlen_u16(str);
    text_w = (int32_t)len * (int32_t)MYGRAPHICS_CHAR_W;

    /* Allineamento orizzontale all'interno del box visibile */
    if (align_h == MYGRAPHICS_ALIGN_H_CENTER)
    {
        start_x = box_left + (eff_w - text_w) / 2;
    }
    else if (align_h == MYGRAPHICS_ALIGN_H_RIGHT)
    {
        start_x = box_left + eff_w - text_w;
    }
    else
    {
        start_x = box_left;
    }

    /* Allineamento verticale all'interno del box visibile */
    if (align_v == MYGRAPHICS_ALIGN_V_MIDDLE)
    {
        start_y = box_top + (eff_h - (int32_t)MYGRAPHICS_CHAR_H) / 2;
    }
    else if (align_v == MYGRAPHICS_ALIGN_V_BOTTOM)
    {
        start_y = box_top + eff_h - (int32_t)MYGRAPHICS_CHAR_H;
    }
    else
    {
        start_y = box_top;
    }

    if (start_x < box_left)
    {
        start_x = box_left;
    }
    if (start_y < box_top)
    {
        start_y = box_top;
    }

    if (start_x >= box_left + eff_w ||
        start_y + (int32_t)MYGRAPHICS_CHAR_H > box_top + eff_h)
    {
        return;
    }

    MyGRAPHICS_draw_text_bound(start_x, start_y,
                 (uint16_t)((box_left + eff_w) - start_x), (uint16_t)MYGRAPHICS_CHAR_H,
                 str, color, bkColor, MYGRAPHICS_CHAR_CLIP_WHOLE);
}

/* --- Bordi rettangolari --- */

static void MyGRAPHICS_draw_rect_border(int32_t x, int32_t y, int32_t w, int32_t h,
                              int32_t thickness, uint16_t color)
{
#ifdef MYGRAPHICS_TRANSPARENT
    if (color == MYGRAPHICS_TRANSPARENT) return;
#endif

    if (w <= 0 || h <= 0 || thickness <= 0)
    {
        return;
    }

    /* Caso rapido: bordo da 1 pixel con linee clippate */
    if (thickness == 1)
    {
        int32_t x1 = x + w - 1;
        int32_t y1 = y + h - 1;

        MyGRAPHICS_draw_line(x, y, x1, y, color);

        if (h > 1)
        {
            MyGRAPHICS_draw_line(x, y1, x1, y1, color);
        }

        if (h > 2)
        {
            MyGRAPHICS_draw_line(x, y + 1, x, y1 - 1, color);
            if (w > 1)
            {
                MyGRAPHICS_draw_line(x1, y + 1, x1, y1 - 1, color);
            }
        }
        return;
    }

    /* Se lo spessore copre almeno metà della larghezza o dell'altezza,
     * il rettangolo risulta pieno: disegna un unico blocco clippato. */
    if (thickness * 2 >= w || thickness * 2 >= h)
    {
        MyGRAPHICS_draw_rect(x, y, w, h, color);
        return;
    }

    MyGRAPHICS_draw_rect(x, y, w, thickness, color);
    MyGRAPHICS_draw_rect(x, y + h - thickness, w, thickness, color);
    MyGRAPHICS_draw_rect(x, y + thickness, thickness, h - 2 * thickness, color);
    MyGRAPHICS_draw_rect(x + w - thickness, y + thickness, thickness, h - 2 * thickness, color);
}

void MyGRAPHICS_draw_filled_rect_border(int32_t x, int32_t y, uint16_t w, uint16_t h,
                             uint16_t thickness, uint16_t fillColor, uint16_t borderColor)
{
    if (w == 0u || h == 0u)
    {
        return;
    }

    int32_t W = (int32_t)w;
    int32_t H = (int32_t)h;
    int32_t th = (int32_t)thickness;

#ifdef MYGRAPHICS_TRANSPARENT
    if (fillColor != MYGRAPHICS_TRANSPARENT)
#endif
    {
        if (th == 0)
        {
            MyGRAPHICS_draw_rect(x, y, w, h, fillColor);
        }
        else if (W > 2 * th && H > 2 * th)
        {
            MyGRAPHICS_draw_rect(x + th, y + th,
                                 (uint16_t)(W - 2 * th), (uint16_t)(H - 2 * th), fillColor);
        }
    }

    if (th > 0)
    {
#ifdef MYGRAPHICS_TRANSPARENT
        if (borderColor != MYGRAPHICS_TRANSPARENT)
#endif
        {
            MyGRAPHICS_draw_rect_border(x, y, W, H, th, borderColor);
        }
    }
}
#endif