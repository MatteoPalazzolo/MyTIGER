#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "MyGRAPHICS.h"

/* Harness minimale, zero heap */
static int s_tests_run = 0;
static int s_tests_failed = 0;

#define TEST_ASSERT(cond) do { \
    if (!(cond)) { \
        printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        return false; \
    } \
} while (0)

#define RUN_TEST(fn) do { \
    s_tests_run++; \
    if (!(fn())) { \
        s_tests_failed++; \
        printf("[FAILED] %s\n", #fn); \
    } else { \
        printf("[OK]     %s\n", #fn); \
    } \
} while (0)

static void fill_u16(uint16_t *buf, size_t count, uint16_t color) {
    for (size_t i = 0u; i < count; i++) {
        buf[i] = color;
    }
}

static bool test_surface_lifecycle_and_limits(void) {
    static uint16_t buf[16u * 16u];

    TEST_ASSERT(MyGRAPHICS_target_create_surface(NULL, 8u, 8u, 8u) == NULL);
    TEST_ASSERT(MyGRAPHICS_target_create_surface(buf, 0u, 8u, 8u) == NULL);
    TEST_ASSERT(MyGRAPHICS_target_create_surface(buf, 8u, 0u, 8u) == NULL);
    TEST_ASSERT(MyGRAPHICS_target_create_surface(buf, 10u, 8u, 8u) == NULL);

    MyGRAPHICS_target_t s = MyGRAPHICS_target_create_surface(buf, 8u, 8u, 16u);
    TEST_ASSERT(s != NULL);

    MyGRAPHICS_release_target(s);
    MyGRAPHICS_target_t s2 = MyGRAPHICS_target_create_surface(buf, 4u, 4u, 4u);
    TEST_ASSERT(s2 != NULL);
    MyGRAPHICS_release_target(s2);
    return true;
}

static bool test_surface_opaque_sprite_memcpy(void) {
    enum { STRIDE = 8u };
    static uint16_t dst[STRIDE * 6u];
    static uint16_t spr[4u * 3u];

    fill_u16(dst, sizeof(dst) / sizeof(dst[0]), MYGRAPHICS_COLOR_BLACK);
    for (uint16_t r = 0u; r < 3u; r++) {
        for (uint16_t c = 0u; c < 4u; c++) {
            spr[r * 4u + c] = (c == 1u) ? MYGRAPHICS_COLOR_MAGENTA : MYGRAPHICS_COLOR_RED;
        }
    }

    MyGRAPHICS_target_t surf = MyGRAPHICS_target_create_surface(dst, 8u, 6u, STRIDE);
    TEST_ASSERT(surf != NULL);

    MyGRAPHICS_draw_sprite(surf, 2, 1, 4u, 3u, spr, 4u);

    TEST_ASSERT(dst[1u * STRIDE + 2u] == MYGRAPHICS_COLOR_RED);
    TEST_ASSERT(dst[1u * STRIDE + 3u] == MYGRAPHICS_COLOR_MAGENTA);
    TEST_ASSERT(dst[2u * STRIDE + 5u] == MYGRAPHICS_COLOR_RED);
    TEST_ASSERT(dst[0u * STRIDE + 2u] == MYGRAPHICS_COLOR_BLACK);

    MyGRAPHICS_release_target(surf);
    return true;
}

static bool test_surface_keyed_sprite_and_stride(void) {
    enum { DST_STRIDE = 10u, SRC_STRIDE = 6u };
    static uint16_t dst[DST_STRIDE * 8u];
    static uint16_t spr[SRC_STRIDE * 4u];
    const uint16_t key = MYGRAPHICS_COLOR_CYAN;

    fill_u16(dst, sizeof(dst) / sizeof(dst[0]), MYGRAPHICS_COLOR_BLUE);
    fill_u16(spr, sizeof(spr) / sizeof(spr[0]), key);

    spr[0u * SRC_STRIDE + 0u] = MYGRAPHICS_COLOR_YELLOW;
    spr[1u * SRC_STRIDE + 2u] = MYGRAPHICS_COLOR_GREEN;
    spr[2u * SRC_STRIDE + 3u] = MYGRAPHICS_COLOR_WHITE;
    spr[1u * SRC_STRIDE + 5u] = MYGRAPHICS_COLOR_RED;

    MyGRAPHICS_target_t surf = MyGRAPHICS_target_create_surface(dst, 10u, 8u, DST_STRIDE);
    TEST_ASSERT(surf != NULL);

    MyGRAPHICS_draw_sprite_keyed(surf, 3, 2, 4u, 3u, spr, SRC_STRIDE, key);

    TEST_ASSERT(dst[2u * DST_STRIDE + 3u] == MYGRAPHICS_COLOR_YELLOW);
    TEST_ASSERT(dst[2u * DST_STRIDE + 4u] == MYGRAPHICS_COLOR_BLUE);
    TEST_ASSERT(dst[3u * DST_STRIDE + 5u] == MYGRAPHICS_COLOR_GREEN);
    TEST_ASSERT(dst[4u * DST_STRIDE + 6u] == MYGRAPHICS_COLOR_WHITE);

    MyGRAPHICS_release_target(surf);
    return true;
}

static bool test_clipping_and_draw_surface(void) {
    enum { W = 12u, H = 12u };
    static uint16_t dst[W * H];
    static uint16_t spr[4u * 4u];

    fill_u16(dst, sizeof(dst) / sizeof(dst[0]), MYGRAPHICS_COLOR_BLACK);
    fill_u16(spr, sizeof(spr) / sizeof(spr[0]), MYGRAPHICS_COLOR_GREEN);
    spr[2u * 4u + 2u] = MYGRAPHICS_COLOR_WHITE;

    MyGRAPHICS_target_t dst_t = MyGRAPHICS_target_create_surface(dst, W, H, W);
    MyGRAPHICS_target_t src_t = MyGRAPHICS_target_create_surface(spr, 4u, 4u, 4u);
    TEST_ASSERT(dst_t != NULL && src_t != NULL);

    MyGRAPHICS_draw_sprite(dst_t, -2, -2, 4u, 4u, spr, 4u);
    TEST_ASSERT(dst[0u] == MYGRAPHICS_COLOR_WHITE);
    TEST_ASSERT(dst[1u * W + 1u] == MYGRAPHICS_COLOR_GREEN);

    MyGRAPHICS_draw_surface(dst_t, src_t, 7, 7);
    TEST_ASSERT(dst[7u * W + 7u] == MYGRAPHICS_COLOR_GREEN);
    TEST_ASSERT(dst[10u * W + 10u] == MYGRAPHICS_COLOR_GREEN);
    TEST_ASSERT(dst[11u * W + 11u] == MYGRAPHICS_COLOR_BLACK);
	
    MyGRAPHICS_release_target(src_t);
    MyGRAPHICS_release_target(dst_t);
    return true;
}

static bool test_lcd_real_driver_smoke(void) {
    static uint16_t spr[8u * 8u];
    fill_u16(spr, sizeof(spr) / sizeof(spr[0]), MYGRAPHICS_COLOR_RED);
    spr[3u * 8u + 3u] = MYGRAPHICS_COLOR_MAGENTA;
    spr[4u * 8u + 4u] = MYGRAPHICS_COLOR_MAGENTA;

    MyGRAPHICS_target_t lcd = MyGRAPHICS_target_acquire_lcd();
    TEST_ASSERT(lcd != NULL);
    TEST_ASSERT(MyGRAPHICS_target_acquire_lcd() == lcd);

    MyGRAPHICS_clear(lcd, MYGRAPHICS_COLOR_BLACK);
    MyGRAPHICS_draw_line(lcd, 0, 0, 239, 0, MYGRAPHICS_COLOR_YELLOW);
    MyGRAPHICS_draw_rect(lcd, 10, 10, 20, 20, MYGRAPHICS_COLOR_BLUE);
    MyGRAPHICS_draw_sprite(lcd, 40, 40, 8u, 8u, spr, 8u);
    MyGRAPHICS_draw_sprite_keyed(lcd, 60, 40, 8u, 8u, spr, 8u, MYGRAPHICS_COLOR_MAGENTA);

    MyGRAPHICS_release_target(lcd); /* no-op sicuro */
    return true;
}

int MyGRAPHICS_run_test_suite(void) {
    RUN_TEST(test_surface_lifecycle_and_limits);
    RUN_TEST(test_surface_opaque_sprite_memcpy);
    RUN_TEST(test_surface_keyed_sprite_and_stride);
    RUN_TEST(test_clipping_and_draw_surface);
    RUN_TEST(test_lcd_real_driver_smoke);

    printf("\nSummary: %d/%d passed\n", s_tests_run - s_tests_failed, s_tests_run);
    return (s_tests_failed == 0) ? 0 : 1;
}