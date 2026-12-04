// fmtest.c -- the six-operator voice against its rules: spectra from Bessel functions, decays in dB a second, the
// operators' connections, a bank in and out.
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fm6.h"
#define SR 48000.
static int bad; static void ok(int c, const char *w) { printf("%s %s\n", c ? "ok  " : "FAIL", w); bad += !c; }
static fm_patch_t base(void) {
    fm_patch_t p; memset(&p, 0, sizeof p); for (int k = 0; k < 6; k++) { fm_op_t *o = &p.op[k]; for (int i = 0; i < 4; i++) { o->r[i] = 99; o->l[i] = i < 3 ? 99 : 0; } o->coarse = 1; o->det = 7; o->bp = 39; }
    for (int i = 0; i < 4; i++) { p.pr[i] = 99; p.pl[i] = 50; } p.tr = 24; p.osync = 1; strcpy(p.name, "TEST"); return p;
}
static double *play(const fm_patch_t *p, int note, int vel, double sec, double off) {
    const int n = (int)(sec * SR); double *d = calloc((size_t)n + 64, sizeof *d); fm_voice_t v; fm_lfo_t l = {0}; uint32_t r = 1; int32_t b[32];
    fm_lfo_set(&l, p); fm_on(&v, p, note, vel, (float)SR, 32, &r, &l);
    for (int i = 0; i + 32 <= n; i += 32) { if (off > 0 && i / SR >= off) fm_off(&v); memset(b, 0, sizeof b); fm_lfo_tick(&l, 32 / SR); fm_tick(&v, &l, (float)(log2(440) + (note - 69) / 12.), 0, 0, b); for (int k = 0; k < 32; k++) d[i + k] = b[k] / 67108864.; }
    return d;
}
static double amp(const double *d, int from, int n, double f) { complex double s = 0; for (int i = 0; i < n; i++) s += d[from + i] * (.5 - .5 * cos(2 * M_PI * i / n)) * cexp(-2 * M_PI * I * f * i / SR); return 4 * cabs(s) / n; }
static double rms(const double *d, int from, int n) { double s = 0; for (int i = 0; i < n; i++) s += d[from + i] * d[from + i]; return sqrt(s / n); }
int main(void) {
    fm_init(); char w[200];
    // one operator into another, at a few levels: the sidebands are Bessel functions of the index
    for (int ol = 60; ol <= 99; ol += 13) {
        fm_patch_t p = base(); p.alg = 31 - 27; p.op[0].ol = 99; p.op[1].ol = (uint8_t)ol; p.op[1].coarse = 3;       // algorithm 5: 2 into 1, and two more pairs, silent
        double *d = play(&p, 57, 127, 1, 0); const double f = 220, I0 = 4 * M_PI * pow(2, (ol - 99) / 8.), full = 1. / 3; double worst = 0;
        for (int k = -3; k <= 3; k++) { double want = 0; for (int j = -40; j <= 40; j++) if (fabs(fabs((1 + 3. * j) * f) - fabs((1 + 3. * k) * f)) < 1) want += ((1 + 3 * j) < 0 ? -1 : 1) * jn(j, I0); const double got = amp(d, 12000, 24000, fabs((1 + 3. * k) * f)) / full; worst = fmax(worst, fabs(got - fabs(want))); }
        snprintf(w, sizeof w, "modulator at %d: index %.2f, sidebands within %.4f of Bessel's", ol, I0, worst); ok(worst < .012, w); free(d);
    }
    // decays
    for (int r = 20; r <= 65; r += 15) {
        fm_patch_t p = base(); p.alg = 31; p.op[0].ol = 99; p.op[0].r[1] = (uint8_t)r; p.op[0].l[1] = 0; p.op[0].l[2] = 0;
        const int q = r * 41 / 64; const double want = .2819 * pow(2, q / 4) * (1 + .25 * (q % 4)); const double t = 20 / want; double *d = play(&p, 57, 127, t + .6, 0); const double hold = 0;
        const int a = (int)((hold + .05) * SR), n = (int)fmin(t * SR * .1, 4000) / 218 * 218 + 218, b = a + (int)(t * SR * .8); const double got = 20 * log10(rms(d, a, n) / rms(d, b, n)) / ((b - a) / SR);
        snprintf(w, sizeof w, "decay rate %d: %.2f dB a second, the rule says %.2f", r, got, want); ok(fabs(got / want - 1) < .04, w); free(d);
    }
    // each algorithm: how many are heard, by turning each operator on by itself
    static const int car[32] = {2, 2, 2, 2, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 3, 3, 4, 4, 4, 5, 5, 3, 3, 3, 4, 4, 5, 6}; int wrong = 0;
    for (int a = 0; a < 32; a++) { int n = 0; double lev = 0; for (int k = 0; k < 6; k++) { fm_patch_t p = base(); p.alg = (uint8_t)a; p.op[k].ol = 99; double *d = play(&p, 57, 127, .2, 0); const double r = rms(d, 4800, 4364) * sqrt(2); if (r > .01) { n++; lev = r; } free(d); } if (n != car[a] || fabs(lev * n - 1) > .01) { wrong++; printf("  algorithm %d: %d heard at %.3f\n", a + 1, n, lev); } }
    ok(!wrong, "all 32 algorithms: the right operators are heard, at 1/n each");
    // a fixed frequency, a ratio, a transposed and a detuned one
    { fm_patch_t p = base(); p.alg = 31; p.op[0].ol = 99; p.op[0].fix = 1; p.op[0].coarse = 2; p.op[0].fine = 50; double *d = play(&p, 40, 127, 1, 0); const double f = pow(10, 2.5); ok(amp(d, 12000, 24000, f) * 6 > .97, "fixed frequency: 10^2.5 Hz whatever the key"); free(d);
      p = base(); p.alg = 31; p.op[0].ol = 99; p.op[0].coarse = 0; p.op[0].fine = 50; d = play(&p, 69, 127, 1, 0); ok(amp(d, 12000, 24000, 330) * 6 > .97, "a ratio of 0.5 x 1.5"); free(d); }
    // the loudest there is: everything up, hit as hard as it goes
    { fm_patch_t p = base(); double most = 0; for (int al = 0; al < 32; al++) { p.alg = (uint8_t)al; for (int k = 0; k < 6; k++) { p.op[k].ol = 99; p.op[k].kvs = 7; } double *d = play(&p, 57, 127, .3, 0); for (int i = 0; i < 14400; i++) if (fabs(d[i]) > most) most = fabs(d[i]); free(d); }
      snprintf(w, sizeof w, "the loudest note: %.2f (14 of them fit in 32 bits below 2.28)", most); ok(most > 1.5 && most < 1.86, w); }
    // a sound that swells: its loudness is the top's
    { fm_patch_t p = base(); p.alg = 31; p.op[0].ol = 99; fm_loud_t s; fm_loud_start(&s, &p, 69, 100); while (!fm_loud_run(&s, 11)) {} const double now = s.loud; p.op[0].r[0] = 35; fm_loud_start(&s, &p, 69, 100); int n = 1; while (!fm_loud_run(&s, 11)) n++;
      snprintf(w, sizeof w, "a slow swell is as loud as its top: %.3f, at once %.3f, %d lists", s.loud, now, n); ok(s.loud > .85 * now && s.loud < 1.1 * now && n <= 15, w); }
    // a bank in and out again
    { uint8_t a[FM_PACKED], b[FM_PACKED]; srand(3); int diff = 0; for (int i = 0; i < 2000; i++) { fm_patch_t p, q; for (int k = 0; k < FM_PACKED; k++) a[k] = (uint8_t)(rand() & 127); fm_unpack(&p, a); fm_pack(b, &p); fm_unpack(&q, b); if (memcmp(&p, &q, offsetof(fm_patch_t, name)) || strcmp(p.name, q.name)) diff++; } ok(!diff, "2,000 sounds packed and unpacked"); }
    // sounds of any bytes at all, any note: nothing over the top, and none that never ends
    { srand(9); int loud = 0, stuck = 0, nan = 0; uint32_t rnd = 5; double most = 0, longest = 0;
      for (int i = 0; i < 1500; i++) {
          uint8_t a[FM_PACKED]; for (int k = 0; k < FM_PACKED; k++) a[k] = (uint8_t)(rand() & (i & 1 ? 127 : 255)); fm_patch_t p; fm_unpack(&p, a); fm_lfo_t l = {0}; fm_lfo_set(&l, &p);
          const int tick = i & 2 ? 16 : 32, note = rand() % 176 - 24, vel = 1 + rand() % 127; const float rate = 19668.f * (float)(tick / 16); fm_voice_t v; fm_on(&v, &p, note, vel, rate, tick, &rnd, &l); int t = 0; bool over = false;
          for (; t < 1229 * 150 && !over; t++) { if (t == 100) fm_off(&v); static int32_t x[32]; memset(x, 0, sizeof x); fm_lfo_tick(&l, (float)tick / rate); const float e = fm_tick(&v, &l, (float)note / 12.f + 3.03136f, (float)(i % 3) * .5f, i % 5 * 200 - 400, x); if (!(e == e)) nan++; over = e < 0; for (int k = 0; k < tick; k++) { const double m = fabs((double)x[k]) / 67108864.; if (m > most) most = m; if (m > 1.86) loud++; } }
          if (!over) stuck++; if (t / 1229. > longest) longest = t / 1229.;
          fm_loud_t s; fm_loud_start(&s, &p, note, vel); while (!fm_loud_run(&s, 11)) {} if (!(s.loud >= 0 && s.loud < 2)) nan++;
      }
      printf("  the loudest %.3f, the longest %.0f s\n", most, longest); ok(!loud && !stuck && !nan, "1,500 sounds of random bytes"); }
    printf(bad ? "%d FAILED\n" : "fmtest: ok\n", bad); return bad;
}
