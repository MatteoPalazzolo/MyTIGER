#pragma once
#include "MyCOMMON.h"
#include <stdbool.h>

typedef struct knob_ctx MyKNOB_handle_t;
typedef struct {
	uint16_t value;
	int16_t normalized_value;
} MyKNOB_state_t;

MyKNOB_handle_t *MyKNOB_get_handle(void);
MyKNOB_state_t MyKNOB_get_state(MyKNOB_handle_t *handle);