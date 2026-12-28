#include "MyDRAWABLE.h"
#include <stddef.h>

static MyDRAWABLE_drawable_t MyDRAWABLE_make_base(
    MyDRAWABLE_component_type_t type,
    uint16_t z_index
) {
    MyDRAWABLE_drawable_t drawable = {0};
    drawable.prev_pos = (vec2_uint16_t){0};
    drawable.component_type = type;
    drawable.z_index = z_index;
    drawable.needs_redraw = true;
    return drawable;
}

MyDRAWABLE_drawable_t MyDRAWABLE_create_indexed_image(
    const uint8_t              *bitstream_ptr,
    const MyGRAPHICS_palette_t *palette_ptr,
    vec2_uint16_t               native_size,
    uint16_t                    z_index
) {
    MyDRAWABLE_drawable_t drawable = MyDRAWABLE_make_base(
        MYDRAWABLE_COMPONENT_INDEXED_IMAGE,
        z_index
    );

    drawable.component.indexed_image_ptr.bitstream_ptr = bitstream_ptr;
    drawable.component.indexed_image_ptr.palette_ptr   = palette_ptr;
    drawable.component.indexed_image_ptr.native_size   = native_size;

    return drawable;
}

MyDRAWABLE_drawable_t MyDRAWABLE_create_indexed_video(
    const uint8_t              *bitstream_ptr,
    const MyGRAPHICS_palette_t *palette_ptr,
    vec2_uint16_t               native_size,
    uint16_t                    frame_count,
    uint16_t                    z_index
) {
    MyDRAWABLE_drawable_t drawable = MyDRAWABLE_make_base(
        MYDRAWABLE_COMPONENT_INDEXED_VIDEO,
        z_index
    );

    drawable.component.indexed_video_ptr.bitstream_ptr = bitstream_ptr;
    drawable.component.indexed_video_ptr.palette_ptr   = palette_ptr;
    drawable.component.indexed_video_ptr.native_size   = native_size;
    drawable.component.indexed_video_ptr.frame_count   = frame_count;

    return drawable;
}

MyDRAWABLE_drawable_t MyDRAWABLE_create_raw_image(
    const uint16_t   			*bitstream_ptr,
    vec2_uint16_t                native_size,
    uint16_t                     z_index
) {
    MyDRAWABLE_drawable_t drawable = MyDRAWABLE_make_base(
        MYDRAWABLE_COMPONENT_RAW_IMAGE,
        z_index
    );

    drawable.component.raw_image_ptr.bitstream_ptr = bitstream_ptr;
    drawable.component.raw_image_ptr.native_size   = native_size;

    return drawable;
}

MyDRAWABLE_drawable_t MyDRAWABLE_create_raw_video(
    const uint16_t   *bitstream_ptr,
    vec2_uint16_t               native_size,
    uint16_t                    frame_count,
    uint16_t                    z_index
) {
    MyDRAWABLE_drawable_t drawable = MyDRAWABLE_make_base(
        MYDRAWABLE_COMPONENT_RAW_VIDEO,
        z_index
    );

    drawable.component.raw_video_ptr.bitstream_ptr = bitstream_ptr;
    drawable.component.raw_video_ptr.native_size   = native_size;
    drawable.component.raw_video_ptr.frame_count   = frame_count;

    return drawable;
}
/*
MyDRAWABLE_drawable_t MyDRAWABLE_create_text(
    const char                 *text,
    MyGRAPHICS_font_t           font,
    uint16_t          text_color,
    uint16_t          bg_color,
    MyGRAPHICS_align_h_t                   alignment_h,
    MyGRAPHICS_align_v_t                   alignment_v,
    uint16_t                    z_index
) {
    MyDRAWABLE_drawable_t drawable = MyDRAWABLE_make_base(
        MYDRAWABLE_COMPONENT_TEXT,
        z_index
    );

    drawable.component.text_ptr.text        = text;
    drawable.component.text_ptr.font        = font;
    drawable.component.text_ptr.text_color  = text_color;
    drawable.component.text_ptr.bg_color    = bg_color;
    drawable.component.text_ptr.alignment_h = alignment_h;
    drawable.component.text_ptr.alignment_v = alignment_v;

    return drawable;
}
*/
MyDRAWABLE_drawable_t MyDRAWABLE_create_color(
    uint16_t          			color,
    uint16_t                    z_index
) {
    MyDRAWABLE_drawable_t drawable = MyDRAWABLE_make_base(
        MYDRAWABLE_COMPONENT_COLOR,
        z_index
    );

    drawable.component.color = color;

    return drawable;
}