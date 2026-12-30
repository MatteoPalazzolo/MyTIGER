#include "MyAUDIO.h"
#include "MyDAC.h"
#include "MyRIT.h"
#include <stdbool.h>

#define MYAUDIO_SAMPLE_PERIOD     (SystemCoreClock / MYAUDIO_TARGET_SAMPLE_RATE_HZ)
#define MYAUDIO_RIT_SAMPLE_PERIOD (MYAUDIO_SAMPLE_PERIOD * MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER)

#ifdef SIMULATOR
	#ifndef MYAUDIO_SIM_SPEAKER_SAMPLES
		#define MYAUDIO_SIM_SPEAKER_SAMPLES 64U // Deve essere uguale al valore impostato nel simulatore
	#endif

	#ifndef MYAUDIO_SIM_REF_FREQ_HZ
		#define MYAUDIO_SIM_REF_FREQ_HZ 440U // Frequenza iniziale in init
	#endif

	#define MYAUDIO_ACTIVE_BUF_SIZE    ((uint32_t)MYAUDIO_SIM_SPEAKER_SAMPLES)
	#define MYAUDIO_ACTIVE_SAMPLE_RATE ((uint32_t)MYAUDIO_SIM_REF_FREQ_HZ * (uint32_t)MYAUDIO_SIM_SPEAKER_SAMPLES)
	#define MYAUDIO_ACTIVE_RIT_PERIOD  (SystemCoreClock / MYAUDIO_ACTIVE_SAMPLE_RATE)
	#define MYAUDIO_STEP_MULTIPLIER    1U
#else
	#define MYAUDIO_ACTIVE_BUF_SIZE    ((uint32_t)MYAUDIO_SAMPLES_SIZE)
	#define MYAUDIO_ACTIVE_SAMPLE_RATE ((uint32_t)MYAUDIO_TARGET_SAMPLE_RATE_HZ)
	#define MYAUDIO_ACTIVE_RIT_PERIOD  MYAUDIO_RIT_SAMPLE_PERIOD
	#define MYAUDIO_STEP_MULTIPLIER    ((uint32_t)MYAUDIO_RIT_SAMPLE_PERIOD_MULTIPLIER)
#endif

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
#ifdef SIMULATOR
	const uint64_t phase_limit = (uint64_t)MYAUDIO_ACTIVE_BUF_SIZE << 16;
#else
	const uint32_t phase_mask = ((uint32_t)MYAUDIO_SAMPLES_SIZE << 16) - 1U;
#endif
	int32_t acc = 0;
	int32_t dac_val;
	uint32_t i;

	sample_ticks += MYAUDIO_STEP_MULTIPLIER;

	for (i = 0U; i < MYAUDIO_CHANNEL_NUM; i++) {
		struct audio_channel_ctx *ch = &channels[i];
		uint32_t idx;
		uint32_t buf_idx;
		uint64_t next_phase;

		if (!ch->active || (ch->samples == NULL)) {
			continue;
		}

		idx = ch->config.phase >> 16;
		if (idx >= MYAUDIO_ACTIVE_BUF_SIZE) {
			if (ch->config.loop) {
#ifdef SIMULATOR
				ch->config.phase = (uint32_t)((uint64_t)ch->config.phase % phase_limit);
#else
				ch->config.phase &= phase_mask;
#endif
				idx = ch->config.phase >> 16;
			} else {
				ch->active = false;
				continue;
			}
		}

#ifdef SIMULATOR
		/*
		Leggi il buffer di dimensione 256 come un buffer di dimensione
		MYAUDIO_SIM_SPEAKER_SAMPLES
		*/
		buf_idx = (idx * (uint32_t)MYAUDIO_SAMPLES_SIZE) / MYAUDIO_ACTIVE_BUF_SIZE;
#else
		buf_idx = idx;
#endif

		acc += (int32_t)(*ch->samples)[buf_idx];

		next_phase = (uint64_t)ch->config.phase +
		             ((uint64_t)ch->config.phase_inc * MYAUDIO_STEP_MULTIPLIER);
		if (ch->config.loop) {
#ifdef SIMULATOR
			if (next_phase >= phase_limit) {
				next_phase %= phase_limit;
			}
			ch->config.phase = (uint32_t)next_phase;
#else
			ch->config.phase = (uint32_t)(next_phase & phase_mask);
#endif
		} else if ((next_phase >> 16) >= MYAUDIO_ACTIVE_BUF_SIZE) {
			ch->config.phase = 0U;
			ch->active = false;
		} else {
			ch->config.phase = (uint32_t)next_phase;
		}
	}

	/* Dividere per il numero di canali permette di evitare clipping causati dall'accumulatore */
	acc /= (int32_t)MYAUDIO_CHANNEL_NUM;

	/* 16-bit a 10-bit */
	dac_val = (acc / 64) + 512;
	if (dac_val < 0)    { dac_val = 0; }
	if (dac_val > 1023) { dac_val = 1023; }
	MyDAC_set_value((uint16_t)dac_val);
}

static void _MyAUDIO_init_rit(void) {
	MyDAC_init();
	sample_ticks = 0U;

	MyRIT_init(MYRIT_CLK_DIV1);
	MyRIT_set_match_safe(MYAUDIO_ACTIVE_RIT_PERIOD, 0U);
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

#ifdef SIMULATOR
	/* Keep caller's initial phase in [0..255] units and scale it into [0..N-1] */
	config.phase = (uint32_t)(((uint64_t)config.phase * MYAUDIO_ACTIVE_BUF_SIZE) / MYAUDIO_SAMPLES_SIZE);

	if (initialized && (config.phase_inc > 0U)) {
		/* Invert MyAUDIO_freq_to_phase_inc() so RIT fires at freq * N Hz */
		uint64_t num = (uint64_t)SystemCoreClock << 16;
		uint64_t den = (uint64_t)config.phase_inc * (uint64_t)MYAUDIO_ACTIVE_SAMPLE_RATE;
		uint64_t step64 = (num + (den / 2U)) / den;
		uint32_t step_period = (step64 == 0U) ? 1U : ((step64 > 0xFFFFFFFFULL) ? 0xFFFFFFFFU : (uint32_t)step64);

		/* Advance 1 virtual sample per RIT tick so 1 cycle = N DAC writes */
		config.phase_inc = 1U << 16;

		handle->config = config;
		MyRIT_stop();
		MyRIT_set_match_safe(step_period, 0U);
		MyRIT_reset();
		MyRIT_start();
	} else {
		handle->config = config;
	}
#else
	handle->config = config;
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

	handle->active = value;
	return MYLIB_OK;
}

uint32_t MyAUDIO_freq_to_phase_inc(uint32_t freq_hz) {
	return (uint32_t)(((uint64_t)freq_hz * (uint64_t)MYAUDIO_ACTIVE_BUF_SIZE << 16)
	                  / MYAUDIO_ACTIVE_SAMPLE_RATE);
}