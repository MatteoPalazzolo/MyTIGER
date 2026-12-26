#pragma once
#include <stdint.h>
#include "MyCOMMON.h"
#include "MyTIMER.h"

#if 0

/* Switches (pag24): 
 * KEY1 (INT1, SW4), 
 * KEY2 (INT2, SW3), 
 * INT0 (SW2), 
 * RESET (SW1) */

typedef void (*MyBUTTON_callback_t)(void);

#define NUM_BUTTON_IDS 3
typedef enum { MyBUTTON_INT0=0b001, MyBUTTON_KEY1=0b010, MyBUTTON_KEY2=0b100, MyBUTTON_ALL=0b111 } MyBUTTON_ids_t;
#define NUM_BUTTON_EVENTS 2
typedef enum { MyBUTTON_ONCLICK=0b01, MyBUTTON_ONRELEASE=0b10, MyBUTTON_ONALL=0b11 } MyBUTTON_events_t;

MyLIB_err_t MyBUTTON_init(uint8_t button_flags, uint8_t debounce_flags);
MyLIB_err_t MyBUTTON_bind(MyBUTTON_ids_t button_id, MyBUTTON_events_t event_type, MyBUTTON_callback_t callback);

#endif

typedef enum {
	MYBUTTON_INT0,
	MYBUTTON_KEY1,
	MYBUTTON_KEY2,
	MYBUTTON_NUM_BUTTONS
} MyBUTTON_id_t;

typedef enum {
	MYBUTTON_INTERRUPT_WHILE_PRESSED,
	MYBUTTON_INTERRUPT_ON_PRESSED,
	MYBUTTON_INTERRUPT_WHILE_RELEASED,
	MYBUTTON_INTERRUPT_ON_RELEASED
} MyBUTTON_interrupt_mode_t;

typedef struct button_ctx MyBUTTON_handle_t;

MyBUTTON_handle_t *MyBUTTON_get_handle(MyBUTTON_id_t id);
MyLIB_err_t MyBUTTON_set_interrupt_enabled(MyBUTTON_handle_t *handle, bool enabled);

MyLIB_err_t MyBUTTON_set_callback(MyBUTTON_handle_t *handle, MyBUTTON_interrupt_mode_t mode, void_callback_t callback);
bool MyBUTTON_is_pressed(MyBUTTON_handle_t *handle);