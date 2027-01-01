/* NOTES
 * - MyKNOB_state_t.value: 12 bit unsigned [0..4095]
 * - MyKNOB_state_t.centered_value: 12 bit signed [-2048..2047] in int16_t.
 */
 
#pragma once
#include "MyCOMMON.h"
#include <stdbool.h>

#define MYKNOB_MAX_VALUE            ((uint16_t)((1U << 12) - 1U))
#define MYKNOB_MIN_CENTERED_VALUE   ((int16_t) (-(1 << 11)     ))
#define MYKNOB_MAX_CENTERED_VALUE   ((int16_t) ((1U << 11) - 1U))

typedef struct knob_ctx MyKNOB_handle_t;
typedef struct {
	uint16_t value;				/**< Valore grezzo unsigned a 12 bit (0..4095). */
	int16_t centered_value;		/**< Valore centrato signed a 12 bit (-2048..2047). */
} MyKNOB_state_t;

MyKNOB_handle_t *MyKNOB_get_handle(void);
MyKNOB_state_t MyKNOB_get_state(MyKNOB_handle_t *handle);