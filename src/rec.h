// rec.h -- your own song: 16 patterns of 8 tracks (the drums, and seven sounds), recorded as you play or put in a
// step at a time, played back, and kept on the card as a .pfm file. The notes are in memory the host gives (the
// cart's PSRAM: REC_MEM bytes); the rest is here. Plain C: the cart and the Mac's tests share it.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "fm6.h"

#define REC_TRACKS 8
#define REC_PATS   16
#define REC_MAX    256                  // notes in one track of one pattern
#define REC_TPS    12                   // ticks a step (a 16th note)
#define REC_BAR    (16 * REC_TPS)
#define REC_NAME   16                   // a song's name, its file's without .pfm
#define REC_STORE  (REC_PATS * REC_TRACKS * REC_MAX * 6)                // the notes
#define REC_UNDO   (REC_TRACKS * REC_MAX * 6)                           // one pattern's, for undo
#define REC_HEAD   1584                                                 // a file: this much, the notes, and a CRC
#define REC_FILE   (REC_HEAD + REC_STORE + 4)
#define REC_MEM    (REC_STORE + REC_UNDO + REC_FILE)

typedef struct { uint16_t at; uint8_t note, vel; uint16_t len; } rec_ev_t;     // ticks from the pattern's start, ticks long; a drum's note is 0-11
_Static_assert(sizeof(rec_ev_t) == 6, "a note is 6 bytes, in memory and in a file");

enum { REC_FREE, REC_BUILTIN, REC_FM };
typedef struct {
    uint8_t kind, index;                // REC_*; a built-in sound's place in song_sounds[]
    uint8_t pads, base;                 // how the keypad plays it: SND_*, and pad 1's note
    char name[11];
    float level, cut;                   // its q.lev[], and its filter (q.cutmul[])
    uint8_t fm[FM_PACKED];              // an FM sound's settings, so the song has it with or without its bank
} rec_sound_t;

enum { TIDY_FULL, TIDY_HALF, TIDY_OFF };
typedef struct {
    uint16_t bpm; uint8_t swing, tidy, click, song;                     // swing in %; song: PLAY goes on through the patterns
    uint8_t bars[REC_PATS], times[REC_PATS];                            // 1, 2, 4 or 8 bars; played 1-16 times in the song
    uint16_t n[REC_PATS][REC_TRACKS];
    rec_sound_t snd[REC_TRACKS];
    char name[REC_NAME + 1];            // "" until it's saved
    bool changed;
} rec_song_t;
extern rec_song_t rec;

void rec_init(uint8_t *mem);            // REC_MEM bytes, or NULL: no songs
bool rec_ready(void);
void rec_new(void);
rec_ev_t *rec_ev(int pat, int track);
int rec_len(int pat);                   // in ticks
bool rec_empty(int pat);
int rec_find(int pat, int track, int at);                               // the first note at or after `at`
bool rec_add(int pat, int track, rec_ev_t e);                           // in its place (a note already there at that tick is replaced)
void rec_del(int pat, int track, int i);
void rec_snap(int pat);                 // before a change: what undo brings back
int rec_undo(void);                     // the pattern it changed (undo again: the change again), or -1
int rec_track_of(const rec_sound_t *s); // the track with this sound, or -1
int rec_free_track(void);               // a track to take: no sound, or no notes in any pattern (undo forgets them), or -1
void rec_clear(int pat, int track);
void rec_copy(int from, int to);

// the file: rec_save's bytes (into the REC_FILE at the end of mem; their address), and rec_load (false: not a song,
// and the one there is kept). bi: the built-in sounds' names, to find each by its name
const uint8_t *rec_save(uint32_t *size);
uint8_t *rec_file_buf(void);
bool rec_load(const uint8_t *d, uint32_t n, const char *const *bi, int nbi);

// ---- playing it --------------------------------------------------------------------------------------------
typedef struct {
    void (*on)(int track, int note, int vel);
    void (*off)(int track, int note);
    void (*click)(bool bar);
    void (*moved)(void);                // the pattern changed, or it stopped
} rec_host_t;
typedef struct {
    bool on, recording, counting;
    int pat, pass, tick;                // tick: the next one to play
    float left, tl, sr, abs;            // samples to it, the samples it lasts; ticks since the start
} rec_player_t;
extern rec_player_t play;
void rec_play(const rec_host_t *h, int pat, bool count_in, float sr);
void rec_stop(void);
void rec_run(void);                     // before each sq_block()
void rec_seek(int track);               // after a change to the track playing
void rec_jump(int pat);                 // play that pattern now, from where it is
void rec_record(bool on);
void rec_note_on(int track, int note, int vel);                         // what is played while it records
void rec_note_off(int track, int note);
int rec_step(void);                     // the step playing in its pattern, -1 none
