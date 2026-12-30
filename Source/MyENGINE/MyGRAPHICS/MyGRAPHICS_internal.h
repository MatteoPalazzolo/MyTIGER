#pragma once
#include "MyGRAPHICS.h"

typedef struct {
	void (*draw_point) 		  (MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t color);
	void (*draw_rect)  		  (MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, uint16_t color);
	void (*draw_sprite)		  (MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride);
	void (*draw_sprite_keyed) (MyGRAPHICS_target_t target, int32_t x, int32_t y, uint16_t w, uint16_t h, const uint16_t *buffer, uint16_t stride, uint16_t key_color);
} MyGRAPHICS_ops_t;

typedef struct {
	uint16_t *buffer;
    uint16_t  stride;
} MyGRAPHICS_target_surface_t;

typedef struct {
	bool   	  is_init;
	bool   	  is_locked;
} MyGRAPHICS_target_lcd_t;

typedef enum {
	MYGRAPHICS_TARGET_SURFACE = 0,
	MYGRAPHICS_TARGET_LCD,
} MyGRAPHICS_target_type_t;

struct ctx_target {
	MyGRAPHICS_target_type_t target_type;
	union {
		MyGRAPHICS_target_surface_t surface;
		MyGRAPHICS_target_lcd_t		lcd;
	} target_data;
    uint16_t  width;
    uint16_t  height;
	const MyGRAPHICS_ops_t *ops;
	bool is_use;
};

