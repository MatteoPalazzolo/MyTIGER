#pragma once
#include "MyCOLLIDER.h"
#include "MyDRAWABLE.h"
#include "MyCOMMON.h"

#define MYOBJECT_MAX_OBJECTS 64

typedef struct ctx_object *MyOBJECT_handle_t;

MyOBJECT_handle_t MyOBJECT_create(
	vec2_int16_t  pos,
	vec2_uint16_t size,
	MyCOLLIDER_collider_t *collider,
	MyDRAWABLE_drawable_t  *drawable
);

void MyOBJECT_update_all_previous_transform(void);

void MyOBJECT_set_pos(MyOBJECT_handle_t handle, vec2_int16_t new_pos);
void MyOBJECT_set_size(MyOBJECT_handle_t handle, vec2_uint16_t new_size);

void MyOBJECT_move(MyOBJECT_handle_t handle, vec2_int16_t delta_pos);

vec2_int16_t MyOBJECT_get_pos(MyOBJECT_handle_t handle);

