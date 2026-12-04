// sq.h -- the synth, sampler and drum engine. Single precision, no malloc, no
// libm in the inner loops: it runs on the cart's Cortex-M33 at the console's
// sample rate, and on a computer at any rate (the song's export).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "fm6.h"

#ifndef SQ_MAXSR
#define SQ_MAXSR 20000
#endif
#define SQ_ECHO   (SQ_MAXSR / 2)         // the longest echo, in samples: half a second
#define SQ_BLOCK  32                    // samples a block: notes start on one (1.6 ms)
#define SQ_TICK   16                    // ...and a control tick
#define SQ_TRACKS 12                    // the song's 8, and what is played live: a sound (and the one before it, ringing out), drums, one-shots
#define SQ_LIVE   8
#define SQ_VOICES 14

enum { SQ_SAW, SQ_PULSE, SQ_TRI, SQ_SINE, SQ_OFF };
enum { SQ_LP4, SQ_LP2, SQ_BP };
enum { SQ_SYNTH, SQ_SAMPLE, SQ_DRUMS, SQ_FM };

typedef struct { float a, d, s, r; } sq_adsr_t;       // seconds, level 0-1

typedef struct {                        // one drum: a swept tone, a second tone, filtered noise
    float f0, sweep, sdec;              // Hz, times f0 at the start, the sweep's decay (s)
    float f1, mix1;                     // the second tone and how much
    float tdec, tlev;                   // the tones' decay and level
    float nf, nq, nhp, ndec, nlev;      // the noise: band (Hz), q, 1 = above it, decay, level
    uint8_t bursts;                     // a clap's
    float drive;
    float psg, pdec;                    // the console's own noise channel: level 0-1, decay
    uint8_t choke;                      // drums in the same group cut each other off (0: none)
} sq_drum_t;

typedef struct {
    const int16_t *d;
    uint32_t n;
    float sr, root;                     // its rate, the note that plays it as it is
    uint32_t loop0, loop1;              // 0, 0: none
    uint32_t slice[17]; uint8_t slices; // cut up: note 36 + i plays slice i
} sq_sample_t;

typedef struct {
    uint8_t type, w1, w2, filter, mono, fx_chorus;
    float mix, semi2, cent2, pw, pwm, sub, noise, fm, uni;
    float cut, res, track, envf, drive;                // Hz, 0-1, 0-1, octaves
    sq_adsr_t amp, flt;
    float lfo, lfo_pitch, lfo_cut, lfo_delay;          // Hz, semitones, octaves, s
    float glide;
    float level, dly, rev, duck;
    const sq_sample_t *smp; uint8_t reverse;
    const sq_drum_t *kit; uint8_t kitn;                // note 36 + i plays drum i
    const fm_patch_t *op6;                             // six operators: only amp, glide, level and the effects are ours
} sq_patch_t;

typedef struct {
    uint8_t on, track, note, stage, fstage, gate; float vel, cost;
    uint32_t age;
    float ph1, ph2, ph3, phs, pitch, target, env, fenv, lph, lt, pgain;
    float s1, s2, s3, s4, g, kk;
    float pos, inc; uint32_t end;                      // sampler (pos: fraction kept apart)
    uint32_t ipos;
    float t, tf, te, ne, pe, n1, n2, sw; int burst; const sq_drum_t *dr;
    fm_voice_t fm;
} sq_voice_t;

typedef struct {
    float sr, isr;
    sq_patch_t patch[SQ_TRACKS];
    float cutmul[SQ_TRACKS], lev[SQ_TRACKS], dlev[SQ_TRACKS], bend[SQ_TRACKS];   // automation and performance (bend: semitones)
    float wheel[SQ_TRACKS];             // six operators: the modulation wheel, 0-1
    fm_lfo_t lfo[SQ_TRACKS]; float ds[SQ_TRACKS][6];
    int hi;                             // how many six-operator notes can be made at twice the rate at once
    float budget;                       // what the voices may cost, in ms of the cart's time for 128 samples (0: no limit)
    float throw_;                       // everything into the echo, 0-1
    float crush; float hold; float holdv;                       // master bit of dirt: 0 = off
    sq_voice_t v[SQ_VOICES];
    uint32_t age, rng;
    float peak[SQ_TRACKS];              // each track's loudness, for a meter
    float duck, duckdec;
    float bus[SQ_TRACKS][SQ_BLOCK];
    int16_t dl[SQ_ECHO + 16]; uint32_t dlp, dln; float dfb, dlp1, dhp1, dmix;
    float rv[4][SQ_MAXSR / 20]; uint32_t rvn[4], rvp[4]; float rvl[4], rfb, rmix;
    float ch[SQ_MAXSR / 40]; uint32_t chp; float chph;
    float hp, hpx, comp, gain;
    float psg, psgdec;                  // the noise channel's level, now
    uint8_t psgv[SQ_BLOCK / SQ_TICK];   // its attenuation at each tick of the block just made
} sq_t;

void sq_init(sq_t *q, float sr);
void sq_tempo(sq_t *q, float bpm, float beats, float feedback);      // the echo's time in beats
void sq_on(sq_t *q, int track, int note, float vel);
void sq_off(sq_t *q, int track, int note);                          // note < 0: all of them
void sq_block(sq_t *q, float out[SQ_BLOCK]);                         // -1 to 1
