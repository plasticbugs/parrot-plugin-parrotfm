#include "fm6.h"
#include <math.h>
#include <string.h>

#ifndef SQ_HOT
#define SQ_HOT
#endif
// (the file is built for speed: what only moves bytes about, when a sound or a bank is loaded or saved, for size)
#if defined(__GNUC__) && !defined(__clang__)
#define COLD __attribute__((optimize("Os")))
#else
#define COLD
#endif
// ---- how the operators connect: "65" is 6 into 5, and after the / the feedback, from and to ----------------------------
static const char *const algs[32] = {
    "65 54 43 21/66", "65 54 43 21/22", "65 54 32 21/66", "65 54 32 21/46", "65 43 21/66", "65 43 21/56", "65 53 43 21/66", "65 53 43 21/44",
    "65 53 43 21/22", "64 54 32 21/33", "64 54 32 21/66", "63 53 43 21/22", "63 53 43 21/66", "64 54 43 21/66", "64 54 43 21/22", "65 43 51 31 21/66",
    "65 43 51 31 21/22", "65 54 41 31 21/33", "65 64 32 21/66", "64 54 32 31/33", "65 64 32 31/33", "65 64 63 21/66", "65 64 32/66", "65 64 63/66",
    "65 64/66", "64 54 32/66", "64 54 32/33", "54 43 21/55", "65 43/66", "54 43/55", "65/66", "/66",
};
typedef struct { int8_t in[6], out[6]; uint8_t set, ncar, car, fsrc, fdst; } alg_t;    // in, out: a bus (-1: none, the mix); set: the first to write its bus
static alg_t alg[32];
static int16_t sn[4096];
static uint32_t ex[256];                // 2^27 to 2^28

void fm_init(void) {
    for (int i = 0; i < 4096; i++) sn[i] = (int16_t)lrintf(32767.f * sinf((float)i * (6.2831853f / 4096.f)));
    for (int i = 0; i < 256; i++) ex[i] = (uint32_t)(134217728.f * powf(2.f, ((float)i + .5f) / 256.f));
    for (int a = 0; a < 32; a++) {
        uint8_t m[6] = {0}; alg_t *g = &alg[a]; const char *s = algs[a];
        for (; *s != '/'; s += s[2] == ' ' ? 3 : 2) m[s[1] - '1'] |= (uint8_t)(1 << (s[0] - '1'));
        g->fsrc = (uint8_t)(s[1] - '1'); g->fdst = (uint8_t)(s[2] - '1'); g->ncar = g->car = g->set = 0;
        // operators with the same inputs share a bus, and an operator writes to one bus or to the mix
        uint8_t bus[6], nb = 0;
        for (int o = 0; o < 6; o++) { g->in[o] = -1; if (!m[o]) continue; int b = 0; while (b < nb && bus[b] != m[o]) b++; if (b == nb) bus[nb++] = m[o]; g->in[o] = (int8_t)b; }
        for (int o = 0; o < 6; o++) { g->out[o] = -1; for (int b = 0; b < nb; b++) if (bus[b] >> o & 1) g->out[o] = (int8_t)b; if (g->out[o] < 0) { g->ncar++; g->car |= (uint8_t)(1 << o); } }
        uint8_t done = 0; for (int o = 5; o >= 0; o--) if (g->out[o] >= 0 && !(done >> g->out[o] & 1)) { done |= (uint8_t)(1 << g->out[o]); g->set |= (uint8_t)(1 << o); }
    }
}

// ---- a bank's sounds -------------------------------------------------------------------------------------------------------
static uint8_t cap(int v, int m) { return (uint8_t)(v > m ? m : v); }
COLD void fm_unpack(fm_patch_t *p, const uint8_t *b) {
    for (int k = 0; k < 6; k++, b += 17) {                                      // operator 6 comes first
        fm_op_t *o = &p->op[5 - k];
        for (int i = 0; i < 4; i++) { o->r[i] = cap(b[i] & 127, 99); o->l[i] = cap(b[4 + i] & 127, 99); }
        o->bp = cap(b[8] & 127, 99); o->ld = cap(b[9] & 127, 99); o->rd = cap(b[10] & 127, 99); o->lc = b[11] & 3; o->rc = b[11] >> 2 & 3;
        o->rs = b[12] & 7; o->det = cap(b[12] >> 3 & 15, 14); o->ams = b[13] & 3; o->kvs = b[13] >> 2 & 7; o->ol = cap(b[14] & 127, 99);
        o->fix = b[15] & 1; o->coarse = b[15] >> 1 & 31; o->fine = cap(b[16] & 127, 99);
    }
    for (int i = 0; i < 4; i++) { p->pr[i] = cap(b[i] & 127, 99); p->pl[i] = cap(b[4 + i] & 127, 99); }
    p->alg = b[8] & 31; p->fb = b[9] & 7; p->osync = b[9] >> 3 & 1; p->lspd = cap(b[10] & 127, 99); p->ldly = cap(b[11] & 127, 99); p->pmd = cap(b[12] & 127, 99); p->amd = cap(b[13] & 127, 99);
    p->lsync = b[14] & 1; p->lwave = cap(b[14] >> 1 & 7, 5); p->pms = b[14] >> 4 & 7; p->tr = cap(b[15] & 127, 48);
    for (int i = 0; i < 10; i++) { const uint8_t c = b[16 + i] & 127; p->name[i] = (char)(c >= 'a' && c <= 'z' ? c - 32 : c < 32 || c > 95 ? ' ' : c); }
    p->name[10] = 0; for (int i = 9; i >= 0 && p->name[i] == ' '; i--) p->name[i] = 0;
}
COLD void fm_pack(uint8_t *b, const fm_patch_t *p) {
    for (int k = 0; k < 6; k++, b += 17) {
        const fm_op_t *o = &p->op[5 - k]; memcpy(b, o->r, 4); memcpy(b + 4, o->l, 4); b[8] = o->bp; b[9] = o->ld; b[10] = o->rd; b[11] = (uint8_t)(o->lc | o->rc << 2);
        b[12] = (uint8_t)(o->rs | o->det << 3); b[13] = (uint8_t)(o->ams | o->kvs << 2); b[14] = o->ol; b[15] = (uint8_t)(o->fix | o->coarse << 1); b[16] = o->fine;
    }
    memcpy(b, p->pr, 4); memcpy(b + 4, p->pl, 4); b[8] = p->alg; b[9] = (uint8_t)(p->fb | p->osync << 3); b[10] = p->lspd; b[11] = p->ldly; b[12] = p->pmd; b[13] = p->amd;
    b[14] = (uint8_t)(p->lsync | p->lwave << 1 | p->pms << 4); b[15] = p->tr; const size_t n = strlen(p->name); for (size_t i = 0; i < 10; i++) b[16 + i] = (uint8_t)(i < n ? p->name[i] : ' ');
}
COLD static void from_single(uint8_t *b, const uint8_t *s) {                         // a sound by itself is 155 bytes, a byte a setting
    for (int k = 0; k < 6; k++, b += 17, s += 21) {
        memcpy(b, s, 11); b[11] = (uint8_t)((s[11] & 3) | (s[12] & 3) << 2); b[12] = (uint8_t)((s[13] & 7) | (s[20] & 15) << 3); b[13] = (uint8_t)((s[14] & 3) | (s[15] & 7) << 2);
        b[14] = s[16]; b[15] = (uint8_t)((s[17] & 1) | (s[18] & 31) << 1); b[16] = s[19];
    }
    memcpy(b, s, 9); b[9] = (uint8_t)((s[9] & 7) | (s[10] & 1) << 3); memcpy(b + 10, s + 11, 4); b[14] = (uint8_t)((s[15] & 1) | (s[16] & 7) << 1 | (s[17] & 7) << 4); memcpy(b + 15, s + 18, 11);
}
COLD int fm_syx(const uint8_t *d, size_t n, uint8_t *tmp, void (*got)(void *, const uint8_t *, int), void *arg) {
    int banks = 0, singles = 0;
    for (size_t i = 0; i + 6 <= n; ) {
        if (d[i] == 0xF0 && d[i + 1] == 0x43 && !(d[i + 2] & 0x70)) {
            if (d[i + 3] == 9 && d[i + 4] == 0x20 && i + 6 + FM_BANK <= n) { got(arg, d + i + 6, 32); banks++; i += 6 + FM_BANK; continue; }
            if (d[i + 3] == 0 && d[i + 4] == 1 && d[i + 5] == 0x1B && i + 6 + 155 <= n) { from_single(tmp + singles * FM_PACKED, d + i + 6); if (++singles == 32) { got(arg, tmp, 32); banks++; singles = 0; } i += 6 + 155; continue; }
        }
        i++;
    }
    if (singles) { got(arg, tmp, singles); banks++; }
    if (!banks && n >= FM_BANK && n % FM_BANK < 16) for (size_t i = 0; i + FM_BANK <= n; i += FM_BANK) { bool ok = true; for (size_t k = 0; k < FM_BANK; k++) if (d[i + k] & 0x80) { ok = false; break; } if (ok) { got(arg, d + i, 32); banks++; } }   // the sounds with nothing round them
    return banks;
}

// The tables in level(), velocity() and curve() are from Music Synthesizer for Android, Copyright 2012 Google Inc., Apache
// License 2.0 (tools/licenses/Apache-2.0.txt).
// ---- the rules --------------------------------------------------------------------------------------------------------------
static int level(int l) { static const uint8_t low[20] = {0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46}; return l < 20 ? low[l] : 28 + l; }
static int velocity(int vel, int sens) {
    static const uint8_t t[64] = {0, 70, 86, 97, 106, 114, 121, 126, 132, 138, 142, 148, 152, 156, 160, 163, 166, 170, 173, 174, 178, 181, 184, 186, 189, 190, 194, 196, 198, 200, 202, 205,
        206, 209, 211, 214, 216, 218, 220, 222, 224, 225, 227, 229, 230, 232, 233, 235, 237, 238, 240, 241, 242, 243, 244, 246, 246, 248, 249, 250, 251, 252, 253, 254};
    return ((sens * (t[vel >> 1] - 239) + 7) >> 3) * 16;
}
static int curve(int group, int depth, int c) {                                 // 0 -lin, 1 -exp, 2 +exp, 3 +lin
    static const uint8_t e[33] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 14, 16, 19, 23, 27, 33, 39, 47, 56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250};
    const int s = c == 0 || c == 3 ? group * depth * 329 >> 12 : e[group > 32 ? 32 : group] * depth * 329 >> 15;
    return c < 2 ? -s : s;
}
static float exp2q(float x) {
    union { float f; int32_t i; } u; const float fl = floorf(x), f = x - fl;
    u.i = ((int)fl + 127) << 23; return u.f * (1.f + f * (0.695977f + f * (0.2251f + f * 0.078923f)));
}
static float per_second(int q) { q = q > 63 ? 63 : q; return (float)((4 + (q & 3)) << (q >> 2)) * 2.99658f; }     // steps: 16/65536 of one at 49,096 Hz, times 2 every 4
static float cents(int note) {                                                  // a step of detune, by where the note is
    static const float c[11] = {3.27f, 2.93f, 2.46f, 1.98f, 1.56f, 1.20f, .91f, .68f, .50f, .37f, .27f};
    float x = (float)note / 12.f; x = x < 0 ? 0 : x > 9.99f ? 9.99f : x; const int i = (int)x; return c[i] + (c[i + 1] - c[i]) * (x - (float)i);
}
enum { HOLD = 3, GO = 4 };              // an envelope's stages: 0-2 on the way to levels 1-3, then held there, then on the way to level 4
#define ST 65536
#define JUMP (1716 * ST)                // where a rising level starts
static void stage(fm_opv_t *o, int st) {
    o->st = (uint8_t)st; o->step = 0; o->goal = 0;                              // (held: a fall of nothing, and never there)
    if (st == HOLD) return;
    const int e = st == GO ? 3 : st;
    if (o->to[e] > o->lvl) { if (o->lvl < JUMP) o->lvl = JUMP; o->goal = INT32_MAX; }        // up: envelope() does it
    else { o->step = (int32_t)(o->rate[e] * ST); o->goal = o->to[e]; if (st < 3 && o->to[e] == o->lvl) o->wait = 480.f / o->rate[e]; }      // a stage that stays where it is still takes its time
}
void fm_lfo_set(fm_lfo_t *l, const fm_patch_t *p) {
    const int s = p->lspd ? 165 * p->lspd >> 6 : 1; l->hz = (float)(s * (s < 160 ? 11 : 11 + ((s - 160) >> 2))) * (1.f / 176.f); l->wave = p->lwave;
}
void fm_lfo_tick(fm_lfo_t *l, float dt) {                                       // val: -1 to 1
    float p = l->ph + l->hz * dt; if (p >= 1.f) { p -= (float)(int)p; l->rnd = (uint8_t)(l->rnd * 179 + 17); }
    l->ph = p;
    switch (l->wave) {
    case 0: l->val = p < .5f ? 4.f * p - 1.f : 3.f - 4.f * p; break;
    case 1: l->val = p < .5f ? -2.f * p : 2.f - 2.f * p; break;
    case 2: l->val = p < .5f ? 2.f * p : 2.f * p - 2.f; break;
    case 3: l->val = p < .5f ? 1.f : -1.f; break;
    case 4: l->val = (float)sn[(int)(p * 4096.f) & 4095] * (1.f / 32768.f); break;
    default: l->val = (float)((l->rnd ^ 0x80) - 128) * (1.f / 128.f); break;
    }
}
static const uint8_t prate[100] = {1, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 16, 16, 17, 18, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 30, 31, 33, 34, 36, 37, 38, 39,
    41, 42, 44, 46, 47, 49, 51, 53, 54, 56, 58, 60, 62, 64, 66, 68, 70, 72, 74, 76, 79, 82, 85, 88, 91, 94, 98, 102, 106, 110, 115, 120, 125, 130, 135, 141, 147, 153, 159, 165, 171, 178, 185, 193, 202, 211, 232, 243, 254, 255};
static int plevel(int l) {
    static const int8_t lo[17] = {-128, -116, -104, -95, -85, -76, -68, -61, -56, -52, -49, -46, -43, -41, -39, -37, -35}, hi[14] = {38, 40, 43, 46, 49, 53, 58, 65, 73, 82, 92, 103, 115, 127};
    return l < 17 ? lo[l] : l > 85 ? hi[l - 86] : l - 50;
}
static int top_level(const fm_op_t *o) { int m = 0; for (int i = 0; i < 3; i++) if (o->l[i] > m) m = o->l[i]; return m; }
static int out_level(const fm_op_t *o, int key, int vel) {
    const int off = key - o->bp - 17; int ol = level(o->ol) + (off >= 0 ? curve(off / 3, o->rd, o->rc) : curve(-off / 3, o->ld, o->lc)); ol = ol > 127 ? 127 : ol;
    ol = ol * 32 + velocity(vel, o->kvs); return ol < 0 ? 0 : ol;
}
float fm_top(const fm_patch_t *p, int note, int vel) {
    const alg_t *g = &alg[p->alg]; const float hz = exp2q(((float)note - 69.f) * (1.f / 12.f)) * 440.f; float in[4] = {0}, t = 0; note = note < 0 ? 0 : note > 127 ? 127 : note;
    for (int k = 5; k >= 0; k--) {
        const fm_op_t *o = &p->op[k]; if (!o->ol) continue;
        float f = o->fix ? exp2q(3.3219281f * ((float)(o->coarse & 3) + .01f * (float)o->fine)) : hz * (o->coarse ? (float)o->coarse : .5f) * (1.f + .01f * (float)o->fine);
        if (g->in[k] >= 0) f += in[g->in[k]];
        const int x = (level(top_level(o)) >> 1) * 64 + out_level(o, note, vel) - 4256; const float i = x < 1000 ? 0 : 6.2831853f * exp2q((float)x * (1.f / 256.f) - 14.f);
        if (g->fsrc == k && p->fb && i > .9f * (float)(1 << (7 - p->fb)) * 2.f) f *= 8.f;       // fed back that hard, it's a saw and then noise
        if (g->out[k] < 0) { if (f > t) t = f; continue; }
        if (i >= .05f) in[g->out[k]] += f * (i < .4f ? 1.f : 1.1f + 1.3f * i);       // how many sidebands over about 2%
    }
    return t;
}
void fm_on(fm_voice_t *v, const fm_patch_t *p, int note, int vel, float rate, int tick, uint32_t *rng, fm_lfo_t *l) {
    const alg_t *g = &alg[p->alg]; memset(v, 0, sizeof *v); v->n = (uint8_t)tick; v->k32 = 4294967296.f / rate; v->hz = -1; const float dt = (float)tick / rate;
    const int key = note < 0 ? 0 : note > 127 ? 127 : note; vel = vel < 1 ? 1 : vel > 127 ? 127 : vel;
    static const int16_t share[7] = {0, 0, 256, 406, 512, 594, 662}; v->share = share[g->ncar];      // 1/n each
    const float ct = cents(key); int x = key / 3 - 7; x = x < 0 ? 0 : x > 31 ? 31 : x;
    for (int k = 0; k < 6; k++) {
        const fm_op_t *o = &p->op[k]; fm_opv_t *w = &v->op[k]; const int ol = out_level(o, key, vel), rs = o->rs * x >> 3; int most = 0;
        for (int i = 0; i < 4; i++) { const int t = (level(o->l[i]) >> 1) * 64 + ol - 4256; w->to[i] = (t < 16 ? 16 : t) * ST; if (t > most) most = t; w->rate[i] = per_second((o->r[i] * 41 >> 6) + rs) * dt; }
        if (w->rate[3] < 205.f * dt) w->rate[3] = 205.f * dt;                   // (let go of, the slowest took minutes: 20 s here)
        w->dead = most < 500;                                                   // never to be heard
        // a ratio of the note's frequency, or a frequency
        const float d = (float)(o->det - 7); w->fix = o->fix;
        if (o->fix) { w->mul = exp2q(3.3219281f * ((float)(o->coarse & 3) + .01f * (float)o->fine) + (d > 0 ? d * .0008f : 0)); w->inc = (uint32_t)(w->mul * v->k32); }
        else w->mul = (o->coarse ? (float)o->coarse : .5f) * (1.f + .01f * (float)o->fine) * exp2q(d * ct * (1.f / 1200.f));
        w->ams = o->ams; w->car = g->car >> k & 1;
        *rng = *rng * 1664525u + 1013904223u; w->ph = p->osync ? 0 : *rng;
        w->lvl = w->to[3]; stage(w, 0);
    }
    static const float sens[8] = {0, 10, 20, 33, 55, 92, 153, 255};
    v->alg = p->alg; v->fbs = p->fb ? (uint8_t)(8 - p->fb + 1) : 0; v->gate = 1;
    v->pmd = (float)(165 * p->pmd >> 6) * (1.f / 256.f); v->amd = (float)(165 * p->amd >> 6) * (1.f / 256.f); v->pms = sens[p->pms] * (1.f / 256.f);
    for (int i = 0; i < 4; i++) { v->ptgt[i] = (float)plevel(p->pl[i]) * (1.f / 32.f); v->pinc[i] = (float)prate[p->pr[i]] * (1.f / 21.3f) * dt; }
    v->plv = v->ptgt[3]; v->pst = 0;
    int a = 99 - p->ldly; if (a == 99) v->ld1 = v->ld2 = 1; else { a = (16 + (a & 15)) << (1 + (a >> 4)); v->ld1 = (float)a * (1.f / 176.f) * dt; a &= 0xFF80; v->ld2 = (float)(a < 128 ? 128 : a) * (1.f / 176.f) * dt; }
    if (p->lsync) l->ph = .5f - 1e-4f;
}
void fm_off(fm_voice_t *v) { if (!v->gate) return; v->gate = 0; v->pst = 3; for (int k = 0; k < 6; k++) { v->op[k].wait = 0; stage(&v->op[k], GO); } }

// an envelope's tick when it isn't just falling: up, or from one stage to the next
static void SQ_HOT envelope(fm_opv_t *o, float dt) {                           // dt: ticks
    while (dt > 0 && o->st != HOLD) {
        const int e = o->st == GO ? 3 : o->st; const int32_t t = o->to[e];
        if (e == 3 && o->lvl == t) {                                            // let go of, and there
            if (t > 700 * ST) { o->to[3] = 16 * ST; o->rate[3] = 1; stage(o, GO); continue; }       // (a sound that would never stop does)
            o->step = 0; o->goal = 0; return;
        }
        if (o->wait > 0) { if (o->wait > dt) { o->wait -= dt; return; } dt -= o->wait; o->wait = 0; stage(o, e + 1); continue; }
        if (t > o->lvl) {                                                       // up: faster the further below the top it is, in pieces of 256 steps
            const int d = o->lvl >> 24, m = o->lvl & 0xFFFFFF ? 16 - d : 17 - d; const float s = o->rate[e] * (float)(m < 1 ? 1 : m) * ST;
            int32_t to = (d + 1) << 24; if (to > t) to = t;
            if ((float)(to - o->lvl) > s * dt) { o->lvl += (int32_t)(s * dt); return; }
            dt -= (float)(to - o->lvl) / s; o->lvl = to; if (to < t) continue;
        } else { const float s = o->rate[e] * ST; if ((float)(o->lvl - t) > s * dt) { o->lvl -= (int32_t)(s * dt); return; } dt -= (float)(o->lvl - t) / s; o->lvl = t; }
        if (e < 3) stage(o, e + 1);
    }
}

// ---- the operators: y = sin(phase + what comes in) x gain, in 1/2^25 of a turn ------------------------------------------------
#ifdef __ARM_FEATURE_DSP
static inline int32_t GAIN(int32_t g, int32_t s) { int32_t r; __asm("smulwb %0, %1, %2" : "=r"(r) : "r"(g), "r"(s)); return r; }
#else
#define GAIN(g, s) ((int32_t)(((int64_t)(g) * (s)) >> 16))
#endif
#define AT(m) t[(p + ((uint32_t)(m) << 7)) >> 20]
// two samples at a time, so the cart loads and stores them in pairs
#define OP(NAME, IN, OUT) static void SQ_HOT NAME(uint32_t p, uint32_t inc, int32_t g, int32_t dg, const int32_t *restrict in, int n, int32_t *restrict out) { \
    const int16_t *const t = sn; const int32_t *const end = out + n; (void)in; \
    do { for (int r = 0; r < 2; r++) { \
        const int32_t m0 = IN[0], m1 = IN[1]; \
        p += inc; const int32_t a = GAIN(g, AT(m0)); g += dg; p += inc; const int32_t b = GAIN(g, AT(m1)); g += dg; \
        OUT; out += 2; in += 2; } } while (out != end); }
#define SET { out[0] = a; out[1] = b; }
#define ADD { const int32_t o0 = out[0], o1 = out[1]; out[0] = o0 + a; out[1] = o1 + b; }
static const int32_t none[2];
OP(op_set, in, SET)
OP(op_add, in, ADD)
#undef AT
#define AT(m) t[((void)(m), p >> 20)]
OP(op_set0, none, SET)
OP(op_add0, none, ADD)
#undef AT
// The operator that feeds itself sounds like the keyboard's only at about its rate, so at the cart's it takes two steps a
// sample (two: each half the phase's).
static void SQ_HOT op_fb(uint32_t p, uint32_t inc, int32_t g, int32_t dg, int n, int32_t *restrict out, int add, int sh, int two, int32_t *f) {
    const int16_t *const t = sn; int32_t y0 = f[0], y1 = f[1]; const int32_t *const end = out + n; const int32_t keep = add ? -1 : 0;
#define STEP { p += inc; const int32_t y = GAIN(g, t[(p + ((uint32_t)((y0 + y1) >> sh) << 7)) >> 20]); y0 = y1; y1 = y; }
    if (two) { inc >>= 1; do { STEP STEP *out = (*out & keep) + y1; out++; g += dg; } while (out != end); }
    else do { STEP *out = (*out & keep) + y1; out++; g += dg; } while (out != end);
#undef STEP
    f[0] = y0; f[1] = y1;
}

static inline int32_t gain_of(int x) { return x < 300 ? 0 : (int32_t)(ex[x & 255] >> (15 - (x >> 8))); }       // 2^27 at 3,840 steps
float SQ_HOT fm_tick(fm_voice_t *v, const fm_lfo_t *l, float oct, float wheel, int tone, int32_t *out) {
    const alg_t *g = &alg[v->alg]; const int n = v->n, sh = n == 32 ? 5 : 4;
    // the pitch: its envelope, then the LFO, which comes in after its delay
    if (v->plv != v->ptgt[v->pst]) { const float t = v->ptgt[v->pst], s = v->pinc[v->pst]; if (v->plv < t) { v->plv += s; if (v->plv > t) v->plv = t; } else { v->plv -= s; if (v->plv < t) v->plv = t; } }
    else if (v->pst < 2) v->pst++;
    if (v->ldel < 1.f) { v->ldel += v->ldel < .5f ? v->ld1 : v->ld2; if (v->ldel > 1.f) v->ldel = 1.f; }
    const float in = v->ldel < .5f ? 0 : (v->ldel - .5f) * 2.f, vib = v->pmd * in > wheel ? v->pmd * in : wheel;
    const float o8 = oct + v->plv + vib * v->pms * l->val;
    if (o8 != v->hz) { v->hz = o8; const float hz = exp2q(o8) * v->k32; for (int k = 0; k < 6; k++) { fm_opv_t *o = &v->op[k]; if (!o->fix) { const float f = hz * o->mul; o->mute = f > 2104533975.f; o->inc = o->mute ? 0 : (uint32_t)f; } } }        // (over 0.49 of the rate)
    int am[4] = {0}; const float amp = v->amd > 0 ? v->amd * in * (.5f - .5f * l->val) : 0;
    if (amp > 0) { static const float as[4] = {0, .2588f, .4274f, 1.f}; for (int i = 1; i < 4; i++) am[i] = (int)(65536.f * .012f * (exp2q(6.463f * amp * as[i]) - 1.f)); }
    int32_t g0[6], dg[6]; int32_t loud = 0; bool over = true;
    for (int k = 0; k < 6; k++) {
        fm_opv_t *o = &v->op[k]; if (o->dead) { g0[k] = dg[k] = 0; continue; }
        const int32_t y = o->lvl - o->step;                                     // most of the time it's falling and not there yet, or held
        if (y > o->goal && !(o->wait > 0)) o->lvl = y; else envelope(o, 1);
        int x = o->lvl >> 16;
        if (o->ams) x -= (x * am[o->ams]) >> 16;
        if (o->car) { x -= v->share; if (o->lvl > 700 * ST || o->st < HOLD || o->to[3] > 700 * ST || (o->st == GO && o->lvl > o->to[3])) over = false; }
        else { x += tone; if (x > 3968) x = 3968; }
        const int32_t to = o->mute ? 0 : gain_of(x);
        if (o->car) loud += to;
        g0[k] = o->gain; dg[k] = (to - o->gain) >> sh; o->gain = to;
    }
    int32_t bus[4][32]; uint8_t live = 0;                                       // four at most (a bus nothing wrote to is none)
    int k = 5;
    if (g->fsrc != g->fdst && v->fbs) {                                         // the two where the feedback goes round more than one
        const int16_t *const t = sn; const int lo = g->fsrc, two = n == 16; uint32_t p[6], c[6]; int32_t gg[6]; int32_t y0 = v->y0, y1 = v->y1;
        for (int j = lo; j <= 5; j++) { p[j] = v->op[j].ph; gg[j] = g0[j]; c[j] = v->op[j].inc >> two; }
        for (int i = 0; i < n; i++) {
            for (int r = 0; r <= two; r++) { int32_t m = (y0 + y1) >> v->fbs; for (int j = 5; j >= lo; j--) { p[j] += c[j]; m = GAIN(gg[j], t[(p[j] + ((uint32_t)m << 7)) >> 20]); } y0 = y1; y1 = m; }
            for (int j = lo; j <= 5; j++) gg[j] += dg[j];
            out[i] += y1;
        }
        v->y0 = y0; v->y1 = y1; k = lo - 1;
    }
    for (; k >= 0; k--) {
        if (!(g0[k] | dg[k])) { if (g->fsrc == k) v->y0 = v->y1 = 0; continue; }
        const int32_t *const src = g->in[k] >= 0 && live >> g->in[k] & 1 ? bus[g->in[k]] : NULL;
        int add = 1; int32_t *dst = out; if (g->out[k] >= 0) { dst = bus[g->out[k]]; add = live >> g->out[k] & 1; live |= (uint8_t)(1 << g->out[k]); }
        const uint32_t ph = v->op[k].ph, inc = v->op[k].inc;
        if (g->fsrc == k && g->fdst == k && v->fbs) op_fb(ph, inc, g0[k], dg[k], n, dst, add, v->fbs, n == 16, &v->y0);
        else if (src) (add ? op_add : op_set)(ph, inc, g0[k], dg[k], src, n, dst);
        else (add ? op_add0 : op_set0)(ph, inc, g0[k], dg[k], none, n, dst);
    }
    for (k = 0; k < 6; k++) v->op[k].ph += v->op[k].inc * (uint32_t)n;
    return over ? -1.f : (float)loud * (1.f / 134217728.f);
}

#define LR 10000.f                      // a low rate is enough
#define FIRST 104                       // ticks: a third of a second, then if it's still changing
#define LATER 60                        // these, SKIP ticks apart: to four seconds
#define SKIP 19.f
void fm_loud_start(fm_loud_t *s, const fm_patch_t *p, int note, int vel) {
    uint32_t rnd = 1; memset(s, 0, sizeof *s); note += p->tr - 24;
    fm_lfo_set(&s->l, p); fm_on(&s->v, p, note, vel, LR, 32, &rnd, &s->l);
    s->oct = (float)note * (1.f / 12.f) + 3.0313597f; s->left = FIRST + LATER;
}
bool fm_loud_run(fm_loud_t *s, int ticks) {
    static int32_t x[32]; float h1 = s->h1, h2 = s->h2;
    for (; ticks > 0 && s->left > 0; ticks--, s->left--) {
        const bool later = s->left <= LATER;
        if (later) {
            bool still = true; for (int k = 0; k < 6; k++) { fm_opv_t *o = &s->v.op[k]; if (o->dead) continue; if (o->st < HOLD) still = false; envelope(o, SKIP); }
            if (still && s->left > 12) s->left = 12;                            // (time for the sum to get there)
        }
        memset(x, 0, sizeof x); fm_lfo_tick(&s->l, 32.f / LR); if (fm_tick(&s->v, &s->l, s->oct, 0, 0, x) < 0) s->left = 1; float e = 0;
        for (int i = 0; i < 32; i++) { const float a = (float)x[i] * (1.f / 67108864.f); h1 += (a - h1) * .172f; const float b = a - h1; h2 += (b - h2) * .067f; const float c = b - h2; e += c * c; }       // less of what is below 300 Hz and 110 Hz, as an ear has it
        s->sum += (e * (1.f / 32.f) - s->sum) * (later ? .25f : .08f); if (s->sum > s->most) s->most = s->sum;        // over about 40 ms
    }
    s->h1 = h1; s->h2 = h2; s->loud = sqrtf(s->most); return s->left <= 0;
}
