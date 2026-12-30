#include "MyMUSIC.h"
#include "MyTIMER.h"
#include "MyAUDIO.h"
#include "MyAUDIO_waves.h"
#include <stddef.h>

#define BPM_MIN  20U
#define BPM_MAX  1024U
/* 30000U = eighth-note unit (matches earlier MyMUSIC_bpm_to_time_unit_ms); use 60000U for quarter-note units */
#define TIME_UNIT_NUM_MS  30000U

/* Keep MIDI_MAX and static const uint16_t midi_to_hz[128] here */

uint32_t MyMUSIC_bpm_to_time_unit_ms(uint16_t bpm) {
	if (bpm < BPM_MIN) bpm = BPM_MIN;
	else if (bpm > BPM_MAX) bpm = BPM_MAX;
	return TIME_UNIT_NUM_MS / bpm;
}

uint16_t MyMUSIC_midi_to_freq(uint16_t midi_note) {
	if (midi_note == 0U || midi_note > MIDI_MAX) {
		return 0U;
	}
	return midi_to_hz[midi_note];
}

static bool initialized = false;
static MyAUDIO_channel_handle_t *channel = NULL;
static MyTIMER_handle_t *timer = NULL;

static const MyMUSIC_song_t * volatile current_song = NULL;
static volatile bool playing = false;
static volatile uint32_t duration_counter = 0U;
static volatile uint32_t current_note_idx = 0U;
static volatile bool looping = false;

static void play_current_chunk(void) {
	MyMUSIC_chunk_t chunk = current_song->song[current_note_idx];
	uint16_t freq = MyMUSIC_midi_to_freq(chunk.midi_note);
	MyAUDIO_set_channel_enabled(channel, false);
	if (freq != 0U) {
		MyAUDIO_configure_channel(channel, (MyAUDIO_channel_config_t){
			.loop = true,
			.phase = 0U,
			.phase_inc = MyAUDIO_freq_to_phase_inc(freq)
		});
		MyAUDIO_set_channel_enabled(channel, true);
	}
}

static void MyMUSIC_timer_handler(void) {
	if (!playing) {
		return;
	}
	if (current_song == NULL || current_note_idx >= current_song->song_len) {
		MyMUSIC_stop();
		return;
	}

	uint32_t note_dur = current_song->song[current_note_idx].duration;
	if (note_dur == 0U) {
		note_dur = 1U;
	}

	duration_counter++;
	if (duration_counter >= note_dur) {
		duration_counter = 0U;
		current_note_idx++;

		if (current_note_idx >= current_song->song_len) {
			if (looping) {
				current_note_idx = 0U;
			} else {
				MyMUSIC_stop();
				return;
			}
		}
		play_current_chunk();
	}
}

void MyMUSIC_init(void) {
	if (initialized) {
		return;
	}
	MyAUDIO_init(MYAUDIO_USE_RIT);
	channel = MyAUDIO_get_channel_handle(MYAUDIO_CHANNEL_0);
	MyAUDIO_set_channel_samples(channel, (MyAUDIO_samples_buffer_t *)&MyAUDIO_triangle_wave_samples);

	timer = MyTIMER_get_handle(MYTIMER_ID_0);
	NVIC_SetPriority(TIMER0_IRQn, 2U); /* lower than RIT (priority 0) */
	MyTIMER_set_timescale_unit(timer, MYLIB_MILLISECONDS, MYTIMER_DIVIDER_FULL);
	MyTIMER_set_match_callback(timer, MYTIMER_MATCH_0, MyMUSIC_timer_handler);

	initialized = true;
}

void MyMUSIC_stop(void) {
	if (!initialized) {
		return;
	}
	playing = false;
	MyTIMER_stop(timer);
	MyAUDIO_set_channel_enabled(channel, false);
}

bool MyMUSIC_is_playing(void) {
	return playing;
}

void MyMUSIC_play_song(const MyMUSIC_song_t *song, uint8_t bpm_scaler, bool loop) {
	if (song == NULL || song->song == NULL || song->song_len == 0U ||
	    song->song_bpm == 0U || bpm_scaler == 0U) {
		return;
	}
	if (!initialized) {
		MyMUSIC_init();
	}

	MyTIMER_stop(timer);

	current_song = song;
	duration_counter = 0U;
	current_note_idx = 0U;
	looping = loop;
	playing = true;

	uint32_t effective_bpm = (uint32_t)song->song_bpm * bpm_scaler;
	if (effective_bpm > BPM_MAX) {
		effective_bpm = BPM_MAX;
	}
	uint32_t unit_ms = MyMUSIC_bpm_to_time_unit_ms((uint16_t)effective_bpm);
	if (unit_ms == 0U) {
		unit_ms = 1U;
	}

	MyTIMER_init_match(timer, MYTIMER_MATCH_0, unit_ms - 1U,
	                   MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER);

	play_current_chunk();
	MyTIMER_start(timer);
}