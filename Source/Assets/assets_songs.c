#if 0
#include "assets_songs.h"
#include "MyMUSIC.h"

static const MyMUSIC_chunk_t my_rabbies_ronnies_notes[] = {
    {62, 2},
    {67, 2},
    {72, 4},
    {81, 2},
    {76, 2},
    {53, 2},
    {68, 16},
    {0,  16},
};

const MyMUSIC_song_t songtitle_my_rabbies_ronnies = {
    .song_len = sizeof(my_rabbies_ronnies_notes) / sizeof(my_rabbies_ronnies_notes[0]),
    .song_bpm = 120,
    .song     = my_rabbies_ronnies_notes
};

static const MyMUSIC_chunk_t ode_to_joy_notes[] = {
    /* Battuta 1: Mi2 Mi2 Fa2 Sol2 */
    {40, 2}, {40, 2}, {41, 2}, {43, 2},
    /* Battuta 2: Sol2 Fa2 Mi2 Re2 */
    {43, 2}, {41, 2}, {40, 2}, {38, 2},
    /* Battuta 3: Do2 Do2 Re2 Mi2 */
    {36, 2}, {36, 2}, {38, 2}, {40, 2},
    /* Battuta 4: Mi2. Re2 Re2 */
    {40, 3}, {38, 1}, {38, 4},

    /* Battuta 5: Mi2 Mi2 Fa2 Sol2 */
    {40, 2}, {40, 2}, {41, 2}, {43, 2},
    /* Battuta 6: Sol2 Fa2 Mi2 Re2 */
    {43, 2}, {41, 2}, {40, 2}, {38, 2},
    /* Battuta 7: Do2 Do2 Re2 Mi2 */
    {36, 2}, {36, 2}, {38, 2}, {40, 2},
    /* Battuta 8: Re2. Do2 Do2 */
    {38, 3}, {36, 1}, {36, 4}
};

const MyMUSIC_song_t songtitle_ode_to_joy = {
    .song_len = sizeof(ode_to_joy_notes) / sizeof(ode_to_joy_notes[0]),
    .song_bpm = 110,
    .song     = ode_to_joy_notes
};

static const MyMUSIC_chunk_t super_mario_notes[] = {
    /* Intro: Mi Mi - Mi - Do Mi - | Sol - - - Sol(basso) - - - */
    {64, 1}, {64, 1}, {0, 1}, {64, 1}, {0, 1}, {60, 1}, {64, 1}, {0, 1},
    {67, 1}, {0, 3}, {55, 1}, {0, 3},

    /* Tema A (prima frase): Do - - Sol - - Mi - */
    {60, 1}, {0, 2}, {55, 1}, {0, 2}, {52, 1}, {0, 1},
    /* - La - Si - Sib La - */
    {0, 1}, {57, 1}, {0, 1}, {59, 1}, {0, 1}, {58, 1}, {57, 1}, {0, 1},

    /* Tema A (risposta): Sol Mi Sol La - Fa Sol - Mi - Do Re Si - */
    {55, 1}, {64, 1}, {67, 1}, {69, 1}, {0, 1}, {65, 1}, {67, 1}, {0, 1},
    {64, 1}, {0, 1}, {60, 1}, {62, 1}, {59, 1}, {0, 2},

    /* Ripetizione Tema A */
    {60, 1}, {0, 2}, {55, 1}, {0, 2}, {52, 1}, {0, 1},
    {0, 1}, {57, 1}, {0, 1}, {59, 1}, {0, 1}, {58, 1}, {57, 1}, {0, 1},
    {55, 1}, {64, 1}, {67, 1}, {69, 1}, {0, 1}, {65, 1}, {67, 1}, {0, 1},
    {64, 1}, {0, 1}, {60, 1}, {62, 1}, {59, 1}, {0, 2}
};
const MyMUSIC_song_t songtitle_super_mario = {
    .song_len = sizeof(super_mario_notes) / sizeof(super_mario_notes[0]),
    .song_bpm = 100,
    .song     = super_mario_notes
};

const MyMUSIC_chunk_t jingle_bells_notes[] = {
	{0, 22},
	{48, 6},
	{57, 6},
	{55, 6},
	{53, 4},
	{48, 19},
	{48, 2},
	{0, 1},
	{48, 5},
	{57, 6},
	{55, 6},
	{53, 4},
	{0, 1},
	{50, 20},
	{0, 2},
	{50, 5},
	{58, 5},
	{0, 1},
	{57, 6},
	{55, 5},
	{52, 14},
	{0, 2},
	{52, 5},
	{60, 5},
	{0, 1},
	{60, 4},
	{0, 1},
	{58, 6},
	{55, 5},
	{57, 20},
	{0, 2},
	{48, 5},
	{57, 6},
	{55, 6},
	{53, 6},
	{48, 14},
	{0, 1},
	{48, 2},
	{0, 1},
	{48, 8},
	{57, 6},
	{55, 6},
	{53, 5},
	{50, 20},
	{0, 1},
	{50, 6},
	{58, 5},
	{57, 6},
	{55, 5},
	{60, 5},
	{60, 6},
	{60, 5},
	{60, 6},
	{62, 6},
	{60, 6},
	{58, 5},
	{55, 5},
	{53, 10},
	{0, 1},
	{60, 28},
	{0, 2},
	{57, 1},
	{0, 1},
	{57, 2},
	{0, 1},
	{57, 4},
	{0, 1},
	{57, 1},
	{0, 1},
	{57, 2},
	{0, 1},
	{57, 3},
	{0, 2},
	{57, 2},
	{60, 2},
	{0, 1},
	{53, 4},
	{55, 1},
	{57, 9},
	{0, 1},
	{58, 2},
	{58, 2},
	{0, 1},
	{58, 3},
	{0, 2},
	{58, 3},
	{57, 2},
	{57, 3},
	{0, 2},
	{57, 3},
	{55, 1},
	{0, 1},
	{55, 2},
	{57, 3},
	{55, 4},
	{0, 1},
	{60, 5},
	{57, 1},
	{0, 1},
	{57, 2},
	{0, 1},
	{57, 4},
	{0, 1},
	{57, 1},
	{0, 1},
	{57, 2},
	{0, 1},
	{57, 5},
	{57, 1},
	{0, 1},
	{60, 3},
	{53, 4},
	{55, 1},
	{57, 9},
	{0, 1},
	{58, 1},
	{0, 1},
	{58, 2},
	{0, 1},
	{58, 3},
	{0, 1},
	{58, 1},
	{58, 2},
	{57, 2},
	{0, 1},
	{57, 1},
	{0, 1},
	{57, 1}
};
const MyMUSIC_song_t songtitle_jinglebells = {
    .song_len = sizeof(jingle_bells_notes) / sizeof(jingle_bells_notes[0]),
    .song_bpm = 200,
    .song     = jingle_bells_notes
};
#endif

