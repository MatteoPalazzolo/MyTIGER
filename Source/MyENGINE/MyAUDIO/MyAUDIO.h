#pragma once
#include "MyCOMMON.h"
#include <stdbool.h>

#ifdef SIMULATOR
    /* 8000U = 2x fewer ISRs than hardware (drop to 4000U for 4x fewer) */
    #define MYAUDIO_TARGET_SAMPLE_RATE_HZ        8000U
    #define MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER 2U
#else
    #define MYAUDIO_TARGET_SAMPLE_RATE_HZ        16000U
	#define MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER 1U
    /* Keep your existing hardware MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER */
#endif

#define MYAUDIO_SAMPLES_SIZE 256

typedef enum {
	MYAUDIO_CHANNEL_0,
	MYAUDIO_CHANNEL_1,
	MYAUDIO_CHANNEL_2,
	MYAUDIO_CHANNEL_3,
	MYAUDIO_CHANNEL_NUM
} MyAUDIO_channel_id_t;

typedef struct {
	uint32_t phase;
	uint32_t phase_inc;
	bool loop;
} MyAUDIO_channel_config_t;

typedef struct audio_channel_ctx MyAUDIO_channel_handle_t;

typedef int16_t MyAUDIO_samples_buffer_t[MYAUDIO_SAMPLES_SIZE];

typedef enum {
	MYAUDIO_USE_DMA,
	MYAUDIO_USE_RIT
} MyAUDIO_mode_t;

MyLIB_err_t MyAUDIO_init(MyAUDIO_mode_t mode);

MyAUDIO_channel_handle_t *MyAUDIO_get_channel_handle(MyAUDIO_channel_id_t channel_id);

MyLIB_err_t MyAUDIO_configure_channel(MyAUDIO_channel_handle_t *handle, MyAUDIO_channel_config_t config);
MyLIB_err_t MyAUDIO_set_channel_samples(MyAUDIO_channel_handle_t *handle, MyAUDIO_samples_buffer_t *samples);
MyLIB_err_t MyAUDIO_set_channel_enabled(MyAUDIO_channel_handle_t *handle, bool value);

uint32_t MyAUDIO_freq_to_phase_inc(uint32_t freq_hz);