// dac.h -- samples to the SN76489's three volumes, written GAP T apart every
// PER T: three converters that take turns, so each write is picked to cancel
// what is left of the error, below 7 kHz (a search over a few paths). The
// resting level follows the loudness: near silence the chip's steps are fine.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#define DAC_N    128                    // samples a call
#define DAC_SUB  32                     // the resting level's steps
#define DAC_LATE 128                    // the output is this far behind the input
#ifndef DAC_BEAM
#define DAC_BEAM 2
#endif
typedef struct { float s1, s2, cost, l[3]; uint32_t h; } dac_path_t;
#define DAC_MAP 256                     // a level (0 to 1) to the loudest attenuation not above it
typedef struct {
    float amp[3][16], A[3], B[3], iA[3], W[3], R[3], fir[3][8];
    float in[DAC_N + DAC_LATE + 8], peak[16], rest, rel, span, lo;
    dac_path_t p[DAC_BEAM]; int np; uint8_t map[3][DAC_MAP + 1]; uint8_t last[3]; bool held;
} dac_t;
void dac_init(dac_t *d, const float amp[3][16], float per, float gap, float span);
void dac_block(dac_t *d, const float in[DAC_N], uint8_t out[DAC_N][3]);      // attenuations
