#include "MyAUDIO.h"
#include "MyDAC.h"
#include "MyRIT.h"
#include <stdbool.h>

#ifdef SIMULATOR
	#define MYAUDIO_ACTIVE_SAMPLES (MYAUDIO_SIM_SPEAKER_SAMPLES * MYAUDIO_SAMPLES_SCALING)
	#define MYAUDIO_ACTIVE_SAMPLE_RATE (MYAUDIO_SIM_REF_FREQ_HZ * MYAUDIO_SIM_SPEAKER_SAMPLES)
	#define MYAUDIO_RIT_SAMPLE_PERIOD (SystemCoreClock / MYAUDIO_ACTIVE_SAMPLE_RATE)
#else
	#define MYAUDIO_ACTIVE_SAMPLES (MYAUDIO_SAMPLES_SIZE * MYAUDIO_SAMPLES_SCALING)
	#define MYAUDIO_ACTIVE_SAMPLE_RATE (MYAUDIO_TARGET_SAMPLE_RATE_HZ)
	#define MYAUDIO_RIT_SAMPLE_PERIOD ((SystemCoreClock/MYAUDIO_TARGET_SAMPLE_RATE_HZ * MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER))
#endif

struct audio_channel_ctx {
	MyAUDIO_channel_id_t id;
	volatile bool active;
	
	uint8_t volume;
	uint32_t phase;
	MyAUDIO_samples_buffer_t *samples;
	MyAUDIO_channel_config_t config;
};

static struct audio_channel_ctx channels[MYAUDIO_CHANNEL_NUM] = {
	{
		.id = MYAUDIO_CHANNEL_0,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_1,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_2,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_3,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_4,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_5,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_6,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
	{
		.id = MYAUDIO_CHANNEL_7,
		.active = false,
		.volume = MYAUDIO_MAX_VOLUME,
		.phase = 0,
		.samples = NULL,
		.config = {0}
	},
};

static bool initialized = false;

// Implementazione DMA

static void _MyAUDIO_init_dma(void) {}

static void DMAInterruptHandler(void) {}

// Implementazione RIT

#ifdef SIMULATOR

static volatile uint32_t sim_step_scale_q16 = 65536U;
static uint32_t sim_last_period = 0U;	
	
static void _MyAUDIO_update_sim_rit(void) {
	if (!initialized) {
		return;
	}

	uint32_t max_phase_inc = 0U;
	for (uint32_t i = 0U; i < MYAUDIO_CHANNEL_NUM; i++) {
		if (!channels[i].active) {
			continue;
		}
		uint32_t inc = channels[i].config.phase_increment;
		if (inc > max_phase_inc) {
			max_phase_inc = inc;
		}
	}

	if (max_phase_inc == 0U) {
		return;
	}

	uint64_t num = (uint64_t)SystemCoreClock * (uint64_t)MYAUDIO_SAMPLES_SCALING;
	uint64_t den = (uint64_t)max_phase_inc * (uint64_t)MYAUDIO_ACTIVE_SAMPLE_RATE;
	uint64_t step64 = (num + (den / 2U)) / den;

	uint32_t step_period = (step64 == 0U) ? 1U :
	                       ((step64 > 0xFFFFFFFFULL) ? 0xFFFFFFFFU : (uint32_t)step64);

	if (step_period != sim_last_period) {
		uint64_t scale = ((uint64_t)step_period * (uint64_t)MYAUDIO_ACTIVE_SAMPLE_RATE * 65536ULL
		                  + (uint64_t)(SystemCoreClock / 2U)) / (uint64_t)SystemCoreClock;
		uint32_t scale_q16 = (scale > 0xFFFFFFFFULL) ? 0xFFFFFFFFU : (uint32_t)scale;

		MyRIT_stop();
		sim_step_scale_q16 = scale_q16;
		sim_last_period = step_period;
		MyRIT_set_match_safe(step_period, 0U);
		MyRIT_reset();
		MyRIT_start();
	}
}
#endif
	
static void RITInterruptHandler(void) {
	int32_t accumulated = 0;
	for (int i = 0; i < MYAUDIO_CHANNEL_NUM; i++) {
		struct audio_channel_ctx *channel = &channels[i];
		if (!channel->active) continue;
		
		channel->phase += channel->config.phase_increment;
		
		if (channel->phase >= MYAUDIO_ACTIVE_SAMPLES) {
			if (channel->config.loop) {
				channel->phase = channel->phase % MYAUDIO_ACTIVE_SAMPLES;
			}
			else {
				channel->active = false;
				continue;
			}
		}
		#ifdef SIMULATOR
		uint32_t idx = ((uint32_t)channel->phase * MYAUDIO_SAMPLES_SIZE) / MYAUDIO_ACTIVE_SAMPLES;
		#else
		uint32_t idx = (uint32_t)channel->phase / MYAUDIO_SAMPLES_SCALING;
		#endif
		
		int32_t sample_amplitude = (int32_t)(*channel->samples)[idx];
		
		accumulated += (sample_amplitude * channel->volume) / MYAUDIO_MAX_VOLUME;
	}
	int32_t dac_val = (accumulated / ((int32_t)MYAUDIO_CHANNEL_NUM * 64)) + 512;
	if (dac_val < 0) { dac_val = 0; }
	if (dac_val > 1023) { dac_val = 1023; }
	MyDAC_set_value((uint16_t)dac_val);
}

static void _MyAUDIO_init_rit(void) {
	MyDAC_init();
	
	MyRIT_init(MYRIT_CLK_DIV1);
	MyRIT_set_match_safe(MYAUDIO_RIT_SAMPLE_PERIOD, 0U);
	
	#ifdef SIMULATOR
	sim_last_period = MYAUDIO_RIT_SAMPLE_PERIOD;
	sim_step_scale_q16 = 65536U;
	#endif
	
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
	if (handle == NULL) {
		return MYLIB_ERR_INVALID_ARG;
	}
	#ifdef SIMULATOR
	bool changed = config.phase_increment != handle->config.phase_increment;
	#endif
	handle->config = config;
	#ifdef SIMULATOR
	if (changed) _MyAUDIO_update_sim_rit();
	#endif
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
	#ifdef SIMULATOR
	bool changed = handle->active != value;
	#endif
	handle->active = value;
	#ifdef SIMULATOR
	if (changed) _MyAUDIO_update_sim_rit();
	#endif
	return MYLIB_OK;
}

MyLIB_err_t MyAUDIO_set_channel_volume(MyAUDIO_channel_handle_t *handle, uint8_t volume) {
	if (handle == NULL) {
		return MYLIB_ERR_INVALID_ARG;
	}
	
	handle->volume = volume;
	return MYLIB_OK;
}

uint32_t MyAUDIO_freq_to_phase_increment(uint32_t freq_hz) {
	return (uint32_t)(freq_hz * MYAUDIO_ACTIVE_SAMPLES) / MYAUDIO_ACTIVE_SAMPLE_RATE;
}