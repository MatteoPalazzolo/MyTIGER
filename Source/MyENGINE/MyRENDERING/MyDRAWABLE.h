#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "MyGRAPHICS.h"
#include "MySHAPE.h"
#include "MyENGINE_types.h"

typedef enum {
	MYDRAWABLE_COMPONENT_INDEXED_IMAGE,
	MYDRAWABLE_COMPONENT_INDEXED_VIDEO,
	MYDRAWABLE_COMPONENT_RAW_IMAGE,
	MYDRAWABLE_COMPONENT_RAW_VIDEO,
	MYDRAWABLE_COMPONENT_COLOR,
	MYDRAWABLE_COMPONENT_TEXT
} MyDRAWABLE_component_type_t;

typedef struct {
	/* each bit is 2 pixels */
	const uint8_t 				*bitstream_ptr;
	const MyGRAPHICS_palette_t 	*palette_ptr;
	vec2_uint16_t 			 	 native_size;
} MyDRAWABLE_indexed_image_component_t;

typedef struct {
	/* each bit is 2 pixels */
	const uint8_t 				*bitstream_ptr; 
	const MyGRAPHICS_palette_t 	*palette_ptr;
	vec2_uint16_t 			 	 native_size;
	uint16_t 				 	 frame_count;
} MyDRAWABLE_indexed_video_component_t;

typedef struct {
	const uint16_t  			*bitstream_ptr;
	vec2_uint16_t 			 	 native_size;
} MyDRAWABLE_raw_image_component_t;

typedef struct {
	const uint16_t 				*bitstream_ptr;
	vec2_uint16_t 			 	 native_size;
	uint16_t 				 	 frame_count;
} MyDRAWABLE_raw_video_component_t;
/*
typedef struct {
	const char 				*text;
	MyGRAPHICS_font_t		 font;
	uint16_t 		 		 text_color;
	uint16_t 		 		 bg_color;
	MyGRAPHICS_align_h_t 	 alignment_h;
	MyGRAPHICS_align_v_t 	 alignment_v;
} MyDRAWABLE_text_component_t;
*/
typedef struct {
	vec2_uint16_t prev_pos;
	vec2_uint16_t prev_native_size;
	MyDRAWABLE_component_type_t component_type;
	union {
		MyDRAWABLE_indexed_image_component_t 	indexed_image_ptr;
		MyDRAWABLE_indexed_video_component_t 	indexed_video_ptr;
		MyDRAWABLE_raw_image_component_t 		raw_image_ptr;
		MyDRAWABLE_raw_video_component_t 		raw_video_ptr;
		// MyDRAWABLE_text_component_t  		text_ptr;
		uint16_t		 	   					color;
	} component;
	uint16_t z_index;
	bool needs_redraw;
} MyDRAWABLE_drawable_t;

/* factories */
MyDRAWABLE_drawable_t MyDRAWABLE_create_indexed_image(
    const uint8_t                *bitstream_ptr,
    const MyGRAPHICS_palette_t   *palette_ptr,
    vec2_uint16_t                 native_size,
    uint16_t                      z_index
);

MyDRAWABLE_drawable_t MyDRAWABLE_create_indexed_video(
    const uint8_t                *bitstream_ptr,
    const MyGRAPHICS_palette_t   *palette_ptr,
    vec2_uint16_t                 native_size,
    uint16_t                      frame_count,
    uint16_t                      z_index
);

MyDRAWABLE_drawable_t MyDRAWABLE_create_raw_image(
    const uint16_t     			 *bitstream_ptr,
    vec2_uint16_t                 native_size,
    uint16_t                      z_index
);

MyDRAWABLE_drawable_t MyDRAWABLE_create_raw_video(
    const uint16_t     			 *bitstream_ptr,
    vec2_uint16_t                 native_size,
    uint16_t                      frame_count,
    uint16_t                      z_index
);
/*
MyDRAWABLE_drawable_t MyDRAWABLE_create_text(
    const char                   *text,
    MyGRAPHICS_font_t             font,
    MyGRAPHICS_color_t            text_color,
    MyGRAPHICS_color_t            bg_color,
    MyGRAPHICS_align_h_t          alignment_h,
    MyGRAPHICS_align_v_t          alignment_v,
    uint16_t                      z_index
);
*/
MyDRAWABLE_drawable_t MyDRAWABLE_create_color(
    uint16_t            		  color,
    uint16_t                      z_index
);