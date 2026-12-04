// fm6.h -- a six-operator FM voice. It reads the sound banks of the six-operator keyboards of 1983 on (a bank is 32
// sounds of 128 bytes, in a .SYX file), and plays them by the same rules: levels, rates, scaling, the 32 ways to connect
// the operators. It makes its sound at twice the engine's rate.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define FM_PACKED 128                   // a sound in a bank
#define FM_BANK   (32 * FM_PACKED)

typedef struct { uint8_t r[4], l[4], bp, ld, rd, lc, rc, rs, ams, kvs, ol, fix, coarse, fine, det; } fm_op_t;
typedef struct {
    fm_op_t op[6];                      // op[0] is operator 1
    uint8_t pr[4], pl[4], alg, fb, osync, lspd, ldly, pmd, amd, lsync, lwave, pms, tr;
    char name[11];
} fm_patch_t;

typedef struct {                        // an operator of a note
    uint32_t ph, inc; int32_t gain;
    int32_t lvl, step, goal;            // the level, 256 steps a doubling, times 65536; and how far it falls a tick, and to where
    int32_t to[4]; float rate[4], wait, mul;    // the levels (steps x 65536) and the rates (steps a tick); ticks to wait; times the note's frequency
    uint8_t st, car, fix, ams, dead, mute;
} fm_opv_t;
typedef struct {
    fm_opv_t op[6];
    int32_t y0, y1;                     // the feedback's last two
    float plv, ptgt[4], pinc[4], ldel; uint8_t pst, gate;
    uint8_t alg, fbs, n;                // n: samples a tick
    int32_t share;                      // steps off each operator that is heard
    float pmd, amd, pms, ld1, ld2, k32, hz;
} fm_voice_t;
typedef struct { float ph, val; uint8_t wave, rnd; float hz; } fm_lfo_t;        // one for all of a track's notes

void fm_unpack(fm_patch_t *p, const uint8_t b[FM_PACKED]);
void fm_pack(uint8_t b[FM_PACKED], const fm_patch_t *p);
void fm_init(void);                     // the sine table: once
void fm_lfo_set(fm_lfo_t *l, const fm_patch_t *p);
void fm_lfo_tick(fm_lfo_t *l, float dt);
// A note. rate: samples a second; tick: of them in a tick (16 or 32). What the note makes above half the rate folds back
// down: fm_top() is about how high it gets, so a note that goes above can be made at twice the rate.
float fm_top(const fm_patch_t *p, int note, int vel);
void fm_on(fm_voice_t *v, const fm_patch_t *p, int note, int vel, float rate, int tick, uint32_t *rng, fm_lfo_t *l);
void fm_off(fm_voice_t *v);
// a tick, added to out: the level of a note is about 2^26, and up to 1.84 times that for a sound that's louder the harder
// it's hit. oct: the note's pitch now, in octaves from 1 Hz; wheel 0-1:
// vibrato; tone: steps for the modulators (256: twice as much). How loud it is, 0-1; below 0: it's over.
float fm_tick(fm_voice_t *v, const fm_lfo_t *l, float oct, float wheel, int tone, int32_t *out);
// How loud a sound gets, about as an ear has it, in its first third of a second, or in four seconds if it's still changing
// by then: for playing every bank's sounds at one level. It plays the note to itself, a few ticks at a time (fm_loud_run(): true at the end, with loud in it).
typedef struct { fm_voice_t v; fm_lfo_t l; float oct, h1, h2, sum, most, loud; int left; } fm_loud_t;
void fm_loud_start(fm_loud_t *s, const fm_patch_t *p, int note, int vel);
bool fm_loud_run(fm_loud_t *s, int ticks);
// The banks in a file: calls got() for each (32 packed sounds). The single sounds of a file make a bank together.
int fm_syx(const uint8_t *d, size_t n, uint8_t *tmp /* FM_BANK */, void (*got)(void *, const uint8_t *, int count), void *arg);
