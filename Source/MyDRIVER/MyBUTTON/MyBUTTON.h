#pragma once
#include <stdint.h>
#include "MyCOMMON.h"
#include "MyTIMER.h"

typedef enum {
	MYBUTTON_INT0,
	MYBUTTON_KEY1,
	MYBUTTON_KEY2,
	MYBUTTON_NUM_BUTTONS
} MyBUTTON_id_t;

typedef enum {
	// Si consiglia di non usare senza disabilitare gli interrupt dopo aver invocato l'handler
	MYBUTTON_INTERRUPT_WHILE_PRESSED, 
	MYBUTTON_INTERRUPT_ON_PRESSED,
	// Si consiglia di non usare senza disabilitare gli interrupt dopo aver invocato l'handler
	MYBUTTON_INTERRUPT_WHILE_RELEASED,
	MYBUTTON_INTERRUPT_ON_RELEASED
} MyBUTTON_interrupt_mode_t;

typedef struct button_ctx MyBUTTON_handle_t;

MyBUTTON_handle_t *MyBUTTON_get_handle(MyBUTTON_id_t id);
MyLIB_err_t MyBUTTON_set_interrupt_enabled(MyBUTTON_handle_t *handle, bool enabled);

MyLIB_err_t MyBUTTON_set_callback(MyBUTTON_handle_t *handle, MyBUTTON_interrupt_mode_t mode, void_callback_t callback);
bool MyBUTTON_is_pressed(MyBUTTON_handle_t *handle);