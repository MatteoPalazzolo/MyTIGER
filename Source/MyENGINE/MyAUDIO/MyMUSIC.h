#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "MyAUDIO.h"

#define MIDI_MAX 127
#define MIDI_MAX_VELOCITY 128
#define MYMUSIC_MAX_TRACKS 4

typedef struct {
	uint8_t midi_note;
	uint8_t duration;
	uint8_t velocity;
} MyMUSIC_chunk_t;

typedef struct {
	const MyAUDIO_samples_buffer_t *track_samples;
	const MyMUSIC_chunk_t *chunks;
	uint32_t track_len;
} MyMUSIC_track_t;

typedef struct {
    uint32_t song_len;
    uint16_t song_bpm;
    const MyMUSIC_track_t tracks[MYMUSIC_MAX_TRACKS];
} MyMUSIC_song_t;

static const uint16_t midi_to_hz[128] = {
       0,     9,     9,    10,    10,    11,    12,    12,    13,    14,    15,    15, //   0-11  (C-1 - B-1, 0 = pausa)
      16,    17,    18,    19,    21,    22,    23,    24,    26,    28,    29,    31, //  12-23  (C0  - B0)
      33,    35,    37,    39,    41,    44,    46,    49,    52,    55,    58,    62, //  24-35  (C1  - B1)
      65,    69,    73,    78,    82,    87,    92,    98,   104,   110,   117,   123, //  36-47  (C2  - B2)
     131,   139,   147,   156,   165,   175,   185,   196,   208,   220,   233,   247, //  48-59  (C3  - B3)
     262,   277,   294,   311,   330,   349,   370,   392,   415,   440,   466,   494, //  60-71  (C4  - B4)
     523,   554,   587,   622,   659,   698,   740,   784,   831,   880,   932,   988, //  72-83  (C5  - B5)
    1047,  1109,  1175,  1245,  1319,  1397,  1480,  1568,  1661,  1760,  1865,  1976, //  84-95  (C6  - B6)
    2093,  2217,  2349,  2489,  2637,  2794,  2960,  3136,  3322,  3520,  3729,  3951, //  96-107 (C7  - B7)
    4186,  4435,  4699,  4978,  5274,  5588,  5920,  6272,  6645,  7040,  7459,  7902, // 108-119 (C8  - B8)
    8372,  8870,  9397,  9956, 10548, 11175, 11840, 12544                              // 120-127 (C9  - G9)
};
uint16_t MyMUSIC_midi_to_freq(uint16_t midi_note);

void MyMUSIC_init(void);

void MyMUSIC_stop(void);
bool MyMUSIC_is_playing(void);
// void MyMUSIC_play(const MyMUSIC_chunk_t *song_start, uint32_t song_len, uint16_t bpm, bool loop);
void MyMUSIC_play_song(const MyMUSIC_song_t *song, uint8_t bpm_scaler, bool loop);

