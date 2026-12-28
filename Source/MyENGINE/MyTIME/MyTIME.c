#include "MyTIME.h"
#include "MySYSTICK.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// Virtual Timers
struct vtimer_ctx {
	uint16_t idx;
	bool active;
	
	MyTIME_vtimer_mode_t mode;
	bool repeat;
	uint32_t interval;
	void_callback_t callback;
	
	bool running;
	uint32_t start_time;
};

static struct vtimer_ctx vtimers_obj_pool[MYTIME_MAX_VTIMERS] = {};

static uint16_t max_active_counter = 0;
static uint16_t free_stack_counter = 0;
static uint16_t vtimers_free_stack[MYTIME_MAX_VTIMERS] = {};


	
static bool initialized = false;
static bool stopped = true;
	
static volatile uint32_t current_time_ms = 0;
static uint32_t previous_frame_time_ms = 0;
static uint32_t delta_time_ms = 0;



static MyTIME_vtimer_t _MyTIME_create_vtimer(
	uint16_t idx,
	MyTIME_vtimer_mode_t vtimer_mode,
	bool repeat,
	uint32_t interval,
	void_callback_t callback
) {
	vtimers_obj_pool[idx] = (struct vtimer_ctx) {
		.idx = idx,
		.active = true,
			
		.mode = vtimer_mode,
		.repeat = repeat,
		.interval = interval,
		.callback = callback
	};
	return &(vtimers_obj_pool[idx]);
}

MyLIB_err_t MyTIME_init(void) {
	if (initialized) return MYLIB_OK;
	MySYSTICK_handle_t *handle = MySYSTICK_get_handle();
	
	if (handle == NULL) return MYLIB_ERR_NULL_PTR;
	MySYSTICK_set_timescale_unit(handle, MYLIB_MILLISECONDS);
	MySYSTICK_set_callback(handle, MyTIME_interrupt_handler);
	initialized = true;
	stopped = false;
	return MYLIB_OK;
}

MyLIB_err_t MyTIME_set_stopped(bool value) {
	if (!initialized) return MYLIB_ERR_NOT_INITIALIZED;
	stopped = value;
	return MYLIB_OK;
}

uint32_t MyTIME_get_time(void) {
	return current_time_ms;
}

uint32_t MyTIME_get_delta_time(void) {
	return delta_time_ms;
}


static void _MyTIME_handle_vtimer_callback(MyTIME_vtimer_t vtimer) {
	if (vtimer->callback != NULL) vtimer->callback();
	if (vtimer->repeat) MyTIME_start_vtimer(vtimer);
	else MyTIME_destroy_vtimer(vtimer);
}

static void _MyTIME_handle_callbacks_interrupt(void) {
	for (int i = 0; i < max_active_counter; i++) {
		uint32_t elapsed = current_time_ms - vtimers_obj_pool[i].start_time;
		if (vtimers_obj_pool[i].active && vtimers_obj_pool[i].running && vtimers_obj_pool[i].mode == MYTIME_INTERRUPT && vtimers_obj_pool[i].interval >= elapsed) {
			_MyTIME_handle_vtimer_callback(&(vtimers_obj_pool[i]));
		}
	}
}
static void _MyTIME_handle_callbacks_sync(void) {
	MySYSTICK_handle_t *handle = MySYSTICK_get_handle();
	uint32_t execution_time_ms = 0;
	for (int i = 0; i < max_active_counter; i++) {
		uint32_t elapsed = current_time_ms - vtimers_obj_pool[i].start_time;
		if (vtimers_obj_pool[i].active && vtimers_obj_pool[i].running && vtimers_obj_pool[i].mode == MYTIME_SYNC && elapsed >= vtimers_obj_pool[i].interval) {
			uint32_t time_ms_before = MySYSTICK_get_time(handle, MYLIB_MILLISECONDS);
			_MyTIME_handle_vtimer_callback(&(vtimers_obj_pool[i]));
			execution_time_ms += (MySYSTICK_get_time(handle, MYLIB_MILLISECONDS) - time_ms_before);
			if (execution_time_ms >= MYTIME_MAX_CALLBACK_EXECUTION_TIME_MS) return;
		}
	}
}

MyTIME_vtimer_t MyTIME_create_vtimer(
	MyTIME_vtimer_mode_t vtimer_mode,
	bool repeat,
	uint32_t interval,
	void_callback_t callback
) {
	if (!initialized) return NULL;
	if (free_stack_counter <= 0) {
		if (max_active_counter < MYTIME_MAX_VTIMERS) {
			return _MyTIME_create_vtimer(max_active_counter++, vtimer_mode, repeat, interval, callback);
		}
		else {
			return NULL;
		}
	}
	else {
		uint16_t idx = free_stack_counter - 1;
		free_stack_counter--;
		return _MyTIME_create_vtimer(vtimers_free_stack[(idx)], vtimer_mode, repeat, interval, callback);
	}
}
MyLIB_err_t MyTIME_destroy_vtimer(MyTIME_vtimer_t vtimer) {
	if (vtimer == NULL) return MYLIB_ERR_NULL_PTR;
	if (!vtimer->active) return MYLIB_ERR_INVALID_ARG;
	free_stack_counter++;
	vtimers_free_stack[free_stack_counter-1] = vtimer->idx;
	vtimer->active = false;
	return MYLIB_OK;
}

MyLIB_err_t MyTIME_start_vtimer(MyTIME_vtimer_t vtimer) {
	vtimer->start_time = current_time_ms;
	vtimer->running = true;
	return MYLIB_OK;
}
MyLIB_err_t MyTIME_stop_vtimer(MyTIME_vtimer_t vtimer) {
	if (!vtimer->running) return MYLIB_OK;
	vtimer->running = false;
	return MYLIB_OK;
}



void MyTIME_sync_handler(void) {
	delta_time_ms = current_time_ms - previous_frame_time_ms;
	previous_frame_time_ms = current_time_ms;
	_MyTIME_handle_callbacks_sync();
}
void MyTIME_interrupt_handler(void) {
	MySYSTICK_handle_t *handle = MySYSTICK_get_handle();
	if (!stopped) current_time_ms = MySYSTICK_get_time(handle, MYLIB_MILLISECONDS);
	_MyTIME_handle_callbacks_interrupt();
}
