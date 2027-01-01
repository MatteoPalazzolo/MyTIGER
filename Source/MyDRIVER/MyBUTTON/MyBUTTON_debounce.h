#pragma once
#include "MyCOMMON.h"
#include "MyBUTTON.h"

typedef struct debounce_button_ctx MyBUTTON_debounce_handle_t;
typedef struct {
	bool is_pressed;
} MyBUTTON_debounce_status_t;

MyBUTTON_debounce_handle_t *MyBUTTON_debounce_create(MyBUTTON_handle_t *handle);
MyLIB_err_t MyBUTTON_debounce_destroy(MyBUTTON_debounce_handle_t *handle);

MyLIB_err_t MyBUTTON_debounce_set_global_timer(MyTIMER_handle_t *handle, uint32_t delay_ms);
MyLIB_err_t MyBUTTON_debounce_set_callback(MyBUTTON_debounce_handle_t *handle, MyBUTTON_interrupt_mode_t mode, void_callback_t callback);
MyBUTTON_debounce_status_t MyBUTTON_debounce_get_status(MyBUTTON_debounce_handle_t *handle);