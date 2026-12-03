// fmrender.c BANK.syx SOUND OUT.f32 SR HI note:vel:on:off ... -- a bank's sound by itself (SOUND from 1), dry, as floats
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sq.h"
static sq_t q; static uint8_t bank[FM_BANK], tmp[FM_BANK];
static void got(void *a, const uint8_t *d, int n) { int *k = a; if (!(*k)++) memcpy(bank, d, (size_t)n * FM_PACKED); }
int main(int c, char **v) {
    if (c < 7) return 2;
    static uint8_t f[1 << 20]; FILE *i = fopen(v[1], "rb"); if (!i) return 1; const size_t n = fread(f, 1, sizeof f, i); fclose(i); int k = 0; if (!fm_syx(f, n, tmp, got, &k)) return 3;
    static fm_patch_t p; fm_unpack(&p, bank + (atoi(v[2]) - 1) * FM_PACKED); const float sr = (float)atof(v[4]); sq_init(&q, sr); q.hi = atoi(v[5]); q.gain = 1; q.dmix = q.rmix = 0;
    static sq_patch_t sp = {.type = SQ_FM, .level = 1}; sp.op6 = &p; q.patch[0] = sp; double end = 0; for (int a = 6; a < c; a++) { double no, ve, on, of; sscanf(v[a], "%lf:%lf:%lf:%lf", &no, &ve, &on, &of); if (of > end) end = of; }
    FILE *o = fopen(v[3], "wb"); double t = 0; const double bl = SQ_BLOCK / (double)sr;
    for (; t < end + .4; t += bl) {
        for (int a = 6; a < c; a++) { double no, ve, on, of; sscanf(v[a], "%lf:%lf:%lf:%lf", &no, &ve, &on, &of); if (on >= t && on < t + bl) sq_on(&q, 0, (int)no, (float)(ve / 127)); if (of >= t && of < t + bl) sq_off(&q, 0, (int)no); }
        float x[SQ_BLOCK]; sq_block(&q, x); fwrite(q.bus[0], 4, SQ_BLOCK, o);
        memset(q.bus[0], 0, sizeof q.bus[0]);
    }
    fclose(o); fprintf(stderr, "%s\n", p.name); return 0;
}
