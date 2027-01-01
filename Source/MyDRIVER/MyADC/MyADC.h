#pragma once
#include "LPC17xx.h"
#include "MyCOMMON.h"
#include <stdbool.h>

#define MYADC_MIN_VALUE 0
#define MYADC_MAX_VALUE (1 << 12)

typedef enum {
	MYADC_CHANNEL_0 = 0,
	MYADC_CHANNEL_1,
	MYADC_CHANNEL_2,
	MYADC_CHANNEL_3,
	MYADC_CHANNEL_4,
	MYADC_CHANNEL_5,
	MYADC_CHANNEL_6,
	MYADC_CHANNEL_7,
	MYADC_CHANNEL_COUNT
} MyADC_channel_id_t;

typedef enum {
	MYADC_DIVIDER_FULL = 1,
	MYADC_DIVIDER_HALF = 2,
	MYADC_DIVIDER_FOURTH = 0,
	MYADC_DIVIDER_EIGHTH = 3
} MyADC_divider_t;

typedef enum {
	MYADC_INTERRUPT_MODE_CHANNEL = 0,
	MYADC_INTERRUPT_MODE_GLOBAL = 1,
} MyADC_interrupt_mode_t;

typedef struct adc_channel_ctx MyADC_channel_handle_t;

typedef struct {
	bool enabled;
	bool generates_interrupt;
} MyADC_channel_status_t;

typedef struct {
	bool is_overrun;
	bool is_new;
	uint16_t value;
} MyADC_read_result_t;

typedef void (*MyADC_callback_t)();

MyLIB_err_t MyADC_init(MyADC_divider_t divider, MyADC_interrupt_mode_t interrupt_mode);

MyLIB_err_t MyADC_start();
MyLIB_err_t MyADC_stop();

MyLIB_err_t MyADC_convert();

MyADC_channel_handle_t *MyADC_get_channel_handle(MyADC_channel_id_t id);

MyADC_channel_status_t MyADC_get_channel_status(MyADC_channel_handle_t *handle);
MyADC_read_result_t MyADC_read_channel(MyADC_channel_handle_t *handle);

MyLIB_err_t MyADC_enable_channel(MyADC_channel_handle_t *handle);
MyLIB_err_t MyADC_disable_channel(MyADC_channel_handle_t *handle);

MyLIB_err_t MyADC_enable_channel_interrupt(MyADC_channel_handle_t *handle);
MyLIB_err_t MyADC_disable_channel_interrupt(MyADC_channel_handle_t *handle);

MyLIB_err_t MyADC_set_channel_callback(MyADC_channel_handle_t *handle, MyADC_callback_t callback);