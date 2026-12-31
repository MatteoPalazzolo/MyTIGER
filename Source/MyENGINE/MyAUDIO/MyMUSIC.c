#include "MyMUSIC.h"
#include "MyTIMER.h"
#include "MyAUDIO.h"
#include "MyAUDIO_waves.h"
#include <stddef.h>

#define TIME_UNIT_NUM_MS  60000U

struct song_track_ctx {
	MyAUDIO_channel_handle_t *channel;
	const MyMUSIC_track_t *current_track;
	uint32_t current_chunk_idx;
	uint8_t current_note_duration;
	bool finished;
};

uint32_t MyMUSIC_bpm_to_time_unit_ms(uint16_t bpm) {
	return TIME_UNIT_NUM_MS / bpm;
}

uint16_t MyMUSIC_midi_to_freq(uint16_t midi_note) {
	if (midi_note == 0U || midi_note > MIDI_MAX) {
		return 0U;
	}
	return midi_to_hz[midi_note];
}

static bool initialized = false;
static volatile bool playing = false;
static bool looping = false;
static const MyMUSIC_song_t *current_song = NULL;

static const MyAUDIO_channel_id_t channel_ids[MYMUSIC_MAX_TRACKS] = {
	MYAUDIO_CHANNEL_0,
	MYAUDIO_CHANNEL_1,
	MYAUDIO_CHANNEL_2,
	MYAUDIO_CHANNEL_3
};

static struct song_track_ctx song_tracks[MYMUSIC_MAX_TRACKS] = {
	{ .channel = NULL, .current_track = NULL, .current_chunk_idx = 0U, .current_note_duration = 0U, .finished = true },
	{ .channel = NULL, .current_track = NULL, .current_chunk_idx = 0U, .current_note_duration = 0U, .finished = true },
	{ .channel = NULL, .current_track = NULL, .current_chunk_idx = 0U, .current_note_duration = 0U, .finished = true },
	{ .channel = NULL, .current_track = NULL, .current_chunk_idx = 0U, .current_note_duration = 0U, .finished = true }
};

static MyTIMER_handle_t *timer = NULL;

static void stop_track_channel(struct song_track_ctx *track_ctx) {
	if (track_ctx->channel == NULL) {
		return;
	}
	MyAUDIO_set_channel_enabled(track_ctx->channel, false);
	MyAUDIO_configure_channel(track_ctx->channel, (MyAUDIO_channel_config_t){
		.loop = false,
		.phase_increment = 0U
	});
}

static void play_track_chunk(struct song_track_ctx *track_ctx) {
	if (track_ctx->channel == NULL || track_ctx->current_track == NULL ||
	    track_ctx->current_track->chunks == NULL ||
	    track_ctx->current_chunk_idx >= track_ctx->current_track->track_len) {
		stop_track_channel(track_ctx);
		return;
	}

	MyMUSIC_chunk_t chunk = track_ctx->current_track->chunks[track_ctx->current_chunk_idx];
	uint16_t freq = MyMUSIC_midi_to_freq(chunk.midi_note);

	if (freq == 0U) {
		stop_track_channel(track_ctx);
		return;
	}

	MyAUDIO_configure_channel(track_ctx->channel, (MyAUDIO_channel_config_t){
		.loop = true,
		.phase_increment = MyAUDIO_freq_to_phase_increment(freq)
	});
	MyAUDIO_set_channel_enabled(track_ctx->channel, true);
	
	uint32_t volume = (MYAUDIO_MAX_VOLUME * (uint32_t)chunk.velocity) / MIDI_MAX_VELOCITY;
	
	MyAUDIO_set_channel_volume(track_ctx->channel, (uint8_t)volume);
}

static void MyMUSIC_timer_handler(void) {
	if (!playing || current_song == NULL) {
		MyMUSIC_stop();
		return;
	}

	bool any_active = false;
	bool need_play[MYMUSIC_MAX_TRACKS] = {false};
	bool ended_now[MYMUSIC_MAX_TRACKS] = {false};

	for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
		struct song_track_ctx *track_ctx = &song_tracks[i];
		if (track_ctx->finished || track_ctx->current_track == NULL) {
			continue;
		}

		uint32_t note_dur = track_ctx->current_track->chunks[track_ctx->current_chunk_idx].duration;
		if (note_dur == 0U) {
			note_dur = 1U;
		}

		track_ctx->current_note_duration++;
		if (track_ctx->current_note_duration >= note_dur) {
			track_ctx->current_note_duration = 0U;
			track_ctx->current_chunk_idx++;

			if (track_ctx->current_chunk_idx >= track_ctx->current_track->track_len) {
				track_ctx->finished = true;
				ended_now[i] = true;
			} else {
				need_play[i] = true;
				any_active = true;
			}
		} else {
			any_active = true;
		}
	}

	if (!any_active) {
		if (looping) {
			for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
				struct song_track_ctx *track_ctx = &song_tracks[i];
				if (track_ctx->current_track == NULL) {
					continue;
				}
				track_ctx->current_chunk_idx = 0U;
				track_ctx->current_note_duration = 0U;
				track_ctx->finished = false;
				play_track_chunk(track_ctx);
			}
		} else {
			MyMUSIC_stop();
		}
		return;
	}

	for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
		if (ended_now[i]) {
			stop_track_channel(&song_tracks[i]);
		}
	}
	for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
		if (need_play[i]) {
			play_track_chunk(&song_tracks[i]);
		}
	}
}

void MyMUSIC_init(void) {
	if (initialized) {
		return;
	}
	MyAUDIO_init(MYAUDIO_USE_RIT);

	for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
		song_tracks[i].channel = MyAUDIO_get_channel_handle(channel_ids[i]);
	}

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
	looping = false;
	current_song = NULL;
	MyTIMER_stop(timer);

	for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
		song_tracks[i].current_track = NULL;
		song_tracks[i].current_chunk_idx = 0U;
		song_tracks[i].current_note_duration = 0U;
		song_tracks[i].finished = true;
		stop_track_channel(&song_tracks[i]);
	}
}

bool MyMUSIC_is_playing(void) {
	return playing;
}

void MyMUSIC_play_song(const MyMUSIC_song_t *song, uint8_t bpm_scaler, bool loop) {
	if (song == NULL || song->song_bpm == 0U || bpm_scaler == 0U) {
		return;
	}
	if (!initialized) {
		MyMUSIC_init();
	}

	MyTIMER_stop(timer);

	/* Reset every track and clear previous channel state first */
	for (int i = 0; i < MYMUSIC_MAX_TRACKS; i++) {
		song_tracks[i].current_track = NULL;
		song_tracks[i].current_chunk_idx = 0U;
		song_tracks[i].current_note_duration = 0U;
		song_tracks[i].finished = true;
		stop_track_channel(&song_tracks[i]);
	}

	bool has_track = false;
	for (int i = 0; i < MYMUSIC_MAX_TRACKS; i++) {
		const MyMUSIC_track_t *track = &song->tracks[i];
		if (track->chunks == NULL || track->track_len == 0U) {
			continue;
		}

		const MyAUDIO_samples_buffer_t *samples =
			(track->track_samples != NULL) ? track->track_samples : &MyAUDIO_sine_wave_samples;

		song_tracks[i].current_track = track;
		song_tracks[i].current_chunk_idx = 0U;
		song_tracks[i].current_note_duration = 0U;
		song_tracks[i].finished = false;
		MyAUDIO_set_channel_samples(song_tracks[i].channel, (MyAUDIO_samples_buffer_t *)samples);
		has_track = true;
	}

	if (!has_track) {
		current_song = NULL;
		looping = false;
		playing = false;
		return;
	}

	current_song = song;
	looping = loop;
	playing = true;

	uint32_t effective_bpm = (uint32_t)song->song_bpm * bpm_scaler;
	
	uint32_t unit_ms = MyMUSIC_bpm_to_time_unit_ms((uint16_t)effective_bpm);
	if (unit_ms == 0U) {
		unit_ms = 1U;
	}

	MyTIMER_init_match(timer, MYTIMER_MATCH_0, unit_ms - 1U,
	                   MYTIMER_GENERATE_INTERRUPT | MYTIMER_RESET_AFTER);

	for (uint32_t i = 0U; i < MYMUSIC_MAX_TRACKS; i++) {
		if (!song_tracks[i].finished) {
			play_track_chunk(&song_tracks[i]);
		}
	}

	MyTIMER_start(timer);
}