// song.h -- the demo's songs, its groove to play over, and its sounds
#pragma once
#include "sq.h"
#define SONG_BPM 112.f
enum { SONG_SONG, SONG_TOUR, SONG_JAM, SONG_FM, SONG_XMAS };    // the song, each sound by itself, a groove that goes round, the FM sounds' song, a Christmas one
typedef struct {
    sq_t *q; const void *tab; int step, sect, nsect, tr; float left, steplen, bpm;     // tr: semitones the section is up from the song's key
    bool done, round, once[9]; uint8_t wait[9], which; const char *cur[9];
} song_t;
void song_start(song_t *s, sq_t *q, int which);
void song_stop(song_t *s);
void song_run(song_t *s);                       // before each sq_block()
const char *song_part(const song_t *s);
int song_beat(const song_t *s);                 // 0-3, or -1 when nothing plays
uint32_t song_samples(int16_t *at);             // unpacks the samples there; how many (about 134,000)

enum { SND_NOTES, SND_CHORDS, SND_SLICES, SND_DRUMS };
typedef struct { const char *name; const sq_patch_t *p; uint8_t kind, base; float level; } song_sound_t;
extern const song_sound_t song_sounds[];
extern const int song_nsounds;
extern const uint8_t fm_banks[2][4096];         // our FM sounds, 32 a bank
