#pragma once
#include "LPC17xx.h"
#include "MyCOMMON.h"
#include <stdbool.h>

#define MYADC_MIN_VALUE 0
#define MYADC_MAX_VALUE (1 << 12)

typedef enum {
	ADC_CHANNEL_0 = 0,
	ADC_CHANNEL_1,
	ADC_CHANNEL_2,
	ADC_CHANNEL_3,
	ADC_CHANNEL_4,
	ADC_CHANNEL_5,
	ADC_CHANNEL_6,
	ADC_CHANNEL_7,
	ADC_CHANNELS
} MyADC_channel_id_t;

typedef enum {
	MyADC_FULL = 1,
	MyADC_HALF = 2,
	MyADC_FOURTH = 0,
	MyADC_EIGHTH = 3
} MyADC_divider_t;

typedef enum {
	MyADC_CHANNEL_INTERRUPT = 0,
	MyADC_GLOBAL_INTERRUPT = 1,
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