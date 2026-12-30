#include "MyBUTTON_debounce.h"

struct debounce_button_ctx {
	MyBUTTON_handle_t *button_handle;
	bool initialized;
	volatile bool pressed;
	
	void_callback_t on_pressed_callback;
	void_callback_t on_released_callback;
};

static MyTIMER_handle_t *debounce_timer = NULL;
static struct debounce_button_ctx debounce_buttons[MYBUTTON_NUM_BUTTONS] = {0};

static void _ButtonInterruptHandler() {
	if (debounce_timer == NULL) return;
	for (int i = 0; i < MYBUTTON_NUM_BUTTONS; i++) {
		MyBUTTON_debounce_handle_t *handle = &(debounce_buttons[i]);
		if (handle->initialized && (MyBUTTON_is_pressed(handle->button_handle)) && !(handle->pressed)) {
			MyBUTTON_set_interrupt_enabled(handle->button_handle, false);
			handle->pressed = true;
			if (handle->on_pressed_callback != NULL) handle->on_pressed_callback();
		}
	}
}

static void _TimerInterruptHandler() {
	for (int i = 0; i < MYBUTTON_NUM_BUTTONS; i++) {
		MyBUTTON_debounce_handle_t *handle = &(debounce_buttons[i]);
		if (handle->initialized && !MyBUTTON_is_pressed(handle->button_handle) && handle->pressed) {
			MyBUTTON_set_interrupt_enabled(handle->button_handle, true);
			handle->pressed = false;
			if (handle->on_released_callback != NULL) handle->on_released_callback();
		}
	}
}

static MyBUTTON_debounce_handle_t *_MyBUTTON_debounce_init(MyBUTTON_handle_t *handle, int idx) {
	MyBUTTON_debounce_handle_t *debounce_handle = &(debounce_buttons[idx]);
	
	debounce_handle->button_handle = handle;
	debounce_handle->initialized = true;
	debounce_handle->pressed = false;
	debounce_handle->on_pressed_callback = NULL;
	debounce_handle->on_released_callback = NULL;
	
	MyBUTTON_set_callback(handle, MYBUTTON_INTERRUPT_WHILE_PRESSED, _ButtonInterruptHandler);
	MyBUTTON_set_interrupt_enabled(handle, true);
	return debounce_handle;
}
	
MyBUTTON_debounce_handle_t *MyBUTTON_debounce_create(MyBUTTON_handle_t *handle) {
	if (handle == NULL) return NULL;
	for (int i = 0; i < MYBUTTON_NUM_BUTTONS; i++) {
		if (!debounce_buttons[i].initialized) {
			return _MyBUTTON_debounce_init(handle, i);
		}
	}
	return NULL;
}

MyLIB_err_t MyBUTTON_debounce_destroy(MyBUTTON_debounce_handle_t *handle) {
	if (handle == NULL) return MYLIB_ERR_NULL_PTR;
	if (!(handle->initialized)) return MYLIB_ERR_INVALID_ARG;
	MyBUTTON_set_interrupt_enabled(handle->button_handle, false);
	MyBUTTON_set_callback(handle->button_handle, MYBUTTON_INTERRUPT_ON_PRESSED, NULL);
	handle->initialized = false;
	return MYLIB_OK;
}

MyLIB_err_t MyBUTTON_debounce_set_global_timer(MyTIMER_handle_t *handle, uint32_t delay_ms) {
	if (handle == NULL) return MYLIB_ERR_NULL_PTR;
	debounce_timer = handle;
	MyTIMER_set_timescale_unit(handle, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FULL);
	MyTIMER_init_match(handle, MYTIMER_MATCH_0, delay_ms, MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER);
	MyTIMER_set_match_callback(handle, MYTIMER_MATCH_0, _TimerInterruptHandler);
	MyTIMER_start(handle);
	return MYLIB_OK;
}

MyLIB_err_t MyBUTTON_debounce_set_callback(MyBUTTON_debounce_handle_t *handle, MyBUTTON_interrupt_mode_t mode, void_callback_t callback) {
	if (handle == NULL) return MYLIB_ERR_NULL_PTR;
	switch (mode) {
		case MYBUTTON_INTERRUPT_ON_PRESSED:
			handle->on_pressed_callback = callback;
			break;
		case MYBUTTON_INTERRUPT_ON_RELEASED:
			handle->on_released_callback = callback;
			break;
		case MYBUTTON_INTERRUPT_WHILE_PRESSED:
			break;
		case MYBUTTON_INTERRUPT_WHILE_RELEASED:
			break;
	}
	return MYLIB_OK;
}

MyBUTTON_debounce_status_t MyBUTTON_debounce_get_status(MyBUTTON_debounce_handle_t *handle) {
	return (MyBUTTON_debounce_status_t){
		.is_pressed = handle->pressed
	};
}