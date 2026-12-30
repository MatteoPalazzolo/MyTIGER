#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "MyOBJECT_internal.h"

static struct ctx_object object_obj_pool[MYOBJECT_MAX_OBJECTS];

struct ctx_object *MyOBJECT_get_object_pool_ptr(void) {
	return object_obj_pool;
}

MyOBJECT_handle_t MyOBJECT_create(vec2_int16_t pos, vec2_uint16_t size, MyCOLLIDER_collider_t *collider, MyDRAWABLE_drawable_t *drawable) {

	// module-scoped static buffer allocation
	for (uint32_t i = 0; i < MYOBJECT_MAX_OBJECTS; i++) {
		struct ctx_object *obj = object_obj_pool + i;
		if (obj->active) continue;
		
		// init struct
		*obj = (struct ctx_object){
			.active = 1,
			.transform.pos = pos,
			.transform.size = size,
			.prev_transform.pos = {0},
			.prev_transform.size = {0},
			.has_collider = collider != NULL,
			.has_drawable = drawable != NULL,
		};
        if (collider) obj->collider = *collider;
        if (drawable) obj->drawable = *drawable;
		
		return obj;
	}
	
	return NULL;

}

void MyOBJECT_set_pos(MyOBJECT_handle_t handle, vec2_int16_t new_pos) {
	handle->transform.pos = new_pos;
}

void MyOBJECT_set_size(MyOBJECT_handle_t handle, vec2_uint16_t new_size) {
	handle->transform.size = new_size;
}

void MyOBJECT_move(MyOBJECT_handle_t handle, vec2_int16_t delta_pos) {
	MyOBJECT_set_pos(handle, (vec2_int16_t){
		.x = handle->transform.pos.x + delta_pos.x,
		.y = handle->transform.pos.y + delta_pos.y,
	});
}

vec2_int16_t MyOBJECT_get_pos(MyOBJECT_handle_t handle) {
	return handle->transform.pos;
}

void MyOBJECT_update_all_previous_transform(void) {
	for (size_t i = 0; i < MYOBJECT_MAX_OBJECTS; i++) {
		MyOBJECT_handle_t handle =  &object_obj_pool[i];
		handle->prev_transform.pos = handle->transform.pos;
		handle->prev_transform.size = handle->transform.size;	
	}
}