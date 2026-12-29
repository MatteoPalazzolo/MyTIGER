#include "MyAUDIO.h"
#include "MyDAC.h"
#include "MyRIT.h"
#include <stdbool.h>

#define MYAUDIO_SAMPLE_PERIOD (SystemCoreClock / MYAUDIO_TARGET_SAMPLE_RATE_HZ)
#define MYAUDIO_RIT_SAMPLE_PERIOD (MYAUDIO_SAMPLE_PERIOD * MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER)

struct audio_channel_ctx {
	MyAUDIO_channel_id_t id;
	volatile bool active;
	
	MyAUDIO_samples_buffer_t *samples;
	MyAUDIO_channel_config_t config;
};

static struct audio_channel_ctx channels[MYAUDIO_CHANNEL_NUM] = {
	{
		.id = MYAUDIO_CHANNEL_0,
		.active = false,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_1,
		.active = false,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_2,
		.active = false,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_3,
		.active = false,
		.samples = NULL,
		.config = {0}
	},
};

static bool initialized = false;

// Implementazione DMA

static void _MyAUDIO_init_dma(void) {}
	
static void DMAInterruptHandler(void) {}
	
// Implementazione RIT

static volatile uint32_t sample_ticks = 0;

static void RITInterruptHandler(void) {
	const uint32_t phase_mask = ((uint32_t)MYAUDIO_SAMPLES_SIZE << 16) - 1U;
	int32_t acc = 0;
	int32_t dac_val;
	uint32_t i;

	sample_ticks += MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER;

	for (i = 0U; i < MYAUDIO_CHANNEL_NUM; i++) {
		struct audio_channel_ctx *ch = &channels[i];
		uint32_t idx;
		uint64_t next_phase;

		if (!ch->active) {
			continue;
		}

		idx = ch->config.phase >> 16;
		if (idx >= MYAUDIO_SAMPLES_SIZE) {
			if (ch->config.loop) {
				ch->config.phase &= phase_mask;
				idx = ch->config.phase >> 16;
			} else {
				ch->active = false;
				continue;
			}
		}

		acc += (int32_t)(*ch->samples)[idx];

		next_phase = (uint64_t)ch->config.phase +
		             ((uint64_t)ch->config.phase_inc * MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER);
		if (ch->config.loop) {
			ch->config.phase = (uint32_t)(next_phase & phase_mask);
		} else if ((next_phase >> 16) >= MYAUDIO_SAMPLES_SIZE) {
			ch->config.phase = 0U;
			ch->active = false;
		} else {
			ch->config.phase = (uint32_t)next_phase;
		}
	}

	/* Divide by channel count to prevent clipping (no per-channel gain field) */
	acc /= (int32_t)MYAUDIO_CHANNEL_NUM;

	/* Convert signed 16-bit [-32768..32767] to 10-bit [0..1023] */
	dac_val = (acc / 64) + 512;
	if (dac_val < 0)    { dac_val = 0; }
	if (dac_val > 1023) { dac_val = 1023; }
	MyDAC_set_value((uint16_t)dac_val);
}

static void _MyAUDIO_init_rit(void) {
	MyDAC_init();
	sample_ticks = 0U;
	
	/* MYAUDIO_RIT_SAMPLE_PERIOD uses SystemCoreClock (CCLK), so select DIV1 */
	MyRIT_init(MYRIT_CLK_DIV1);
	MyRIT_set_match_safe(MYAUDIO_RIT_SAMPLE_PERIOD, 0U);
	MyRIT_set_callback(RITInterruptHandler);
	MyRIT_reset();
	MyRIT_start();
}



// API comune

MyLIB_err_t MyAUDIO_init(MyAUDIO_mode_t mode) {
	if (initialized) return MYLIB_OK;
	switch (mode) {
		case MYAUDIO_USE_DMA:
			_MyAUDIO_init_dma();
			break;
		case MYAUDIO_USE_RIT:
			_MyAUDIO_init_rit();
			break;
		default:
			return MYLIB_ERR_INVALID_ARG;
	}
	initialized = true;
	return MYLIB_OK;
}

MyAUDIO_channel_handle_t *MyAUDIO_get_channel_handle(MyAUDIO_channel_id_t channel_id) {
	if ((uint32_t)channel_id >= (uint32_t)MYAUDIO_CHANNEL_NUM) {
		return NULL;
	}

	return &channels[channel_id];
}

MyLIB_err_t MyAUDIO_configure_channel(MyAUDIO_channel_handle_t *handle, MyAUDIO_channel_config_t config) {
	if ((handle == NULL) || ((config.phase >> 16) >= MYAUDIO_SAMPLES_SIZE)) {
		return MYLIB_ERR_INVALID_ARG;
	}

	handle->config = config;
	return MYLIB_OK;
}

MyLIB_err_t MyAUDIO_set_channel_samples(MyAUDIO_channel_handle_t *handle, MyAUDIO_samples_buffer_t *samples) {
	if ((handle == NULL) || (samples == NULL)) {
		return MYLIB_ERR_INVALID_ARG;
	}

	handle->samples = samples;
	return MYLIB_OK;
}

MyLIB_err_t MyAUDIO_set_channel_enabled(MyAUDIO_channel_handle_t *handle, bool value) {
	if (handle == NULL) {
		return MYLIB_ERR_INVALID_ARG;
	}

	handle->active = value;
	return MYLIB_OK;
}

uint32_t MyAUDIO_freq_to_phase_inc(uint32_t freq_hz) {
    return (uint32_t)(((uint64_t)freq_hz * (uint64_t)MYAUDIO_SAMPLES_SIZE << 16)
                      / MYAUDIO_TARGET_SAMPLE_RATE_HZ);
}