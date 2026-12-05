#include "sq.h"
#include <math.h>
#include <string.h>

#ifndef SQ_HOT
#define SQ_HOT
#endif
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float sat(float x) { x = x > 1.5f ? 1.5f : x < -1.5f ? -1.5f : x; return x - x * x * x * .14814815f; }   // the top is 1
static inline float noise(uint32_t *r) { *r = *r * 1664525u + 1013904223u; return (float)(int32_t)*r * 4.6566129e-10f; }
static inline float sine(float p) {                  // p 0-1: a 5th-order fit, -80 dB of error
    p -= (float)(int)p; p = p * 4.f - 1.f; if (p > 1.f) p = 2.f - p;
    const float z = p * p; return p * (1.5706268f + z * (-0.6432292f + z * 0.0727102f)) * 0.99992f;
}
static inline float exp2fast(float x) {
    union { float f; int32_t i; } u; const float fl = floorf(x); const float f = x - fl;
    u.i = ((int)fl + 127) << 23; return u.f * (1.f + f * (0.6958f + f * (0.2251f + f * 0.0791f)));
}
static inline float n2f(float n) { return 440.f * exp2fast((n - 69.f) * (1.f / 12.f)); }
void sq_init(sq_t *q, float sr) {
    memset(q, 0, sizeof *q);
    q->sr = sr; q->isr = 1.f / sr; q->rng = 0x12345; q->gain = 1.f; q->dmix = 1.f; q->rmix = 1.f; q->rfb = 0.80f; q->comp = 0.f;
    static const float ms[4] = {29.7f, 37.1f, 41.1f, 43.7f};
    for (int i = 0; i < 4; i++) { q->rvn[i] = (uint32_t)(ms[i] * .001f * sr); if (q->rvn[i] > SQ_MAXSR / 20) q->rvn[i] = SQ_MAXSR / 20; }      // (no faster rate runs past the buffers)
    for (int i = 0; i < SQ_TRACKS; i++) q->cutmul[i] = q->lev[i] = q->dlev[i] = 1.f;
    q->duckdec = 1.f - expf(-1.f / (0.11f * sr / SQ_TICK));
    sq_tempo(q, 120, .75f, .4f); fm_init(); q->hi = 4;
}
void sq_tempo(sq_t *q, float bpm, float beats, float fb) {
    q->dln = (uint32_t)clampf(60.f / bpm * beats * q->sr, 32, SQ_ECHO); q->dfb = fb;
}

static float worth(const sq_voice_t *v, int track) { return (v->dr ? .5f : v->gate ? 2.f : 0.f) + v->env + (float)(v->age) * 1e-6f + (v->track == track ? -.2f : 0.f) + (v->track >= SQ_LIVE ? 1.f : 0.f); }      // what is being played goes last, a held note after a drum's end
static sq_voice_t *pick(sq_t *q, int track) {
    sq_voice_t *b = NULL; float bs = 1e9f;
    for (int i = 0; i < SQ_VOICES; i++) { sq_voice_t *v = &q->v[i]; if (!v->on) return v; const float s = worth(v, track); if (s < bs) { bs = s; b = v; } }
    return b;
}
static float spent(const sq_t *q, const sq_voice_t *but) { float c = 0; for (int i = 0; i < SQ_VOICES; i++) if (q->v[i].on && &q->v[i] != but) c += q->v[i].cost; return c; }
// a voice that costs c (tools/armcount's numbers): others go if it's too much
static void pay(sq_t *q, sq_voice_t *v, float c) {
    v->cost = c; if (q->budget <= 0) return;
    while (spent(q, NULL) > q->budget) {
        sq_voice_t *b = NULL; float bs = 1e9f; for (int i = 0; i < SQ_VOICES; i++) if (q->v[i].on && &q->v[i] != v) { const float s = worth(&q->v[i], v->track); if (s < bs) { bs = s; b = &q->v[i]; } }
        if (!b) return;
        b->on = 0;
    }
}
void sq_on(sq_t *q, int track, int note, float vel) {
    const sq_patch_t *p = &q->patch[track];
    q->age++;
    if (p->type == SQ_DRUMS) {
        const int k = note - 36; if (k < 0 || k >= p->kitn) return;
        const sq_drum_t *d = &p->kit[k];
        if (d->choke) for (int i = 0; i < SQ_VOICES; i++) if (q->v[i].on && q->v[i].dr && q->v[i].dr->choke == d->choke && q->v[i].track == track) q->v[i].on = 0;
        if (d->psg > 0) { q->psg = d->psg * vel; q->psgdec = expf(-(float)SQ_TICK / (d->pdec * q->sr)); }
        if (k == 0) q->duck = 1.f;
        if (d->tlev <= 0 && d->nlev <= 0) return;
        sq_voice_t *v = pick(q, track); memset(v, 0, sizeof *v);
        v->on = 1; v->track = (uint8_t)track; v->note = (uint8_t)note; v->vel = vel; v->age = q->age; v->dr = d; v->gate = 1;
        v->te = v->ne = v->env = 1.f; v->sw = 1.f; v->burst = d->bursts; pay(q, v, d->tlev > 0 ? .16f : .12f);
        return;
    }
    sq_voice_t *v = NULL; bool legato = false; float from = (float)note;
    if (p->mono) for (int i = 0; i < SQ_VOICES; i++) if (q->v[i].on && q->v[i].track == track) { v = &q->v[i]; legato = v->gate; from = v->pitch; }
    if (!v) { v = pick(q, track); memset(v, 0, sizeof *v); v->ph2 = .37f; v->ph3 = .71f; }
    v->on = 1; v->gate = 1; v->track = (uint8_t)track; v->note = (uint8_t)note; v->vel = vel; v->age = q->age; v->dr = NULL;
    v->target = (float)note; v->pitch = p->glide > 0 && p->mono ? from : (float)note;
    if (!legato || p->glide <= 0) { v->stage = v->fstage = 0; v->lt = 0; if (!p->mono) v->env = v->fenv = 0; }
    if (p->type == SQ_FM) {
        const fm_voice_t was = v->fm; const int vl = (int)(vel * 127.f + .5f);
        if (legato) return;                                                     // only the pitch moves
        fm_lfo_set(&q->lfo[track], p->op6); 
        const int key = note + p->op6->tr - 24; int hi = 0; for (int i = 0; i < SQ_VOICES; i++) hi += &q->v[i] != v && q->v[i].on && !q->v[i].dr && q->patch[q->v[i].track].type == SQ_FM && q->v[i].fm.n == 2 * SQ_TICK;
        const float c = p->op6->alg == 3 ? .26f : p->op6->alg == 5 ? .24f : .2f;
        const int os = hi < q->hi && (q->budget <= 0 || spent(q, v) + c + .07f < .85f * q->budget) && (q->hi >= SQ_VOICES || fm_top(p->op6, key, vl) > .53f * q->sr) ? 2 : 1;         // the overtones would fold back down: at twice the rate, if there's time
        fm_on(&v->fm, p->op6, key, vl, (float)os * q->sr, os * SQ_TICK, &q->rng, &q->lfo[track]);
        if (p->mono && v->env > 0) for (int k = 0; k < 6; k++) { v->fm.op[k].ph = was.op[k].ph; v->fm.op[k].gain = was.op[k].gain; v->fm.op[k].lvl = was.op[k].lvl; }
        v->env = 1; pay(q, v, os == 2 ? c + .07f : c);
        return;
    }
    pay(q, v, p->type == SQ_SAMPLE ? .16f : .2f);
    if (p->type == SQ_SAMPLE && p->smp) {
        const sq_sample_t *s = p->smp; uint32_t a = 0, b = s->n; float st = (float)note - s->root;
        if (s->slices) { const int k = (note - 36) % s->slices; a = s->slice[k < 0 ? 0 : k]; b = s->slice[(k < 0 ? 0 : k) + 1]; st = 0; }
        v->inc = s->sr * q->isr * exp2fast(st / 12.f); v->end = b; v->ipos = p->reverse ? b - 2 : a; v->pos = 0; v->phs = (float)a;
    }
}
void sq_off(sq_t *q, int track, int note) {
    for (int i = 0; i < SQ_VOICES; i++) {
        sq_voice_t *v = &q->v[i];
        if (v->on && v->gate && v->track == track && !v->dr && (note < 0 || v->note == note)) { v->gate = 0; v->stage = v->fstage = 3; fm_off(&v->fm); }
    }
}

// an envelope for one tick
static inline float coef(float sec, float ticks) { return sec <= 0.0005f ? 1.f : 1.f - exp2fast(-3.3f / (sec * ticks)); }
static float adsr(const sq_adsr_t *e, uint8_t *st, float x, float ticks) {
    switch (*st) {
    case 0: x += (1.25f - x) * (e->a <= .0005f ? 1.f : 1.f - exp2fast(-2.32f / (e->a * ticks))); if (x >= 1.f) { x = 1.f; *st = 1; } return x;
    case 1: x += (e->s - x) * coef(e->d, ticks); if (fabsf(x - e->s) < .0005f) *st = 2; return x;
    case 2: return e->s;
    default: return x - x * coef(e->r, ticks);
    }
}

static void SQ_HOT drum(sq_t *q, sq_voice_t *v, float *bus) {
    const sq_drum_t *d = v->dr; const float sr = q->sr, isr = q->isr;
    const float td = expf(-isr / d->tdec), nd = expf(-isr / d->ndec), sd = expf(-isr / d->sdec);
    const float g = tanf(3.14159f * clampf(d->nf * isr, .001f, .45f)), k = 1.f / d->nq, a1 = 1.f / (1.f + g * (g + k));
    float t = v->t, tf = v->tf, te = v->te, ne = v->ne, sw = v->sw, s1 = v->n1, s2 = v->n2, bt = v->pe;
    for (int i = 0; i < SQ_BLOCK; i++) {
        float x = 0;
        if (d->tlev > 0) {
            t += d->f0 * (1.f + d->sweep * sw) * isr; t -= (float)(int)t; tf += d->f1 * isr; tf -= (float)(int)tf;
            x = (sine(t) * (1.f - d->mix1) + sine(tf) * d->mix1) * te * d->tlev; sw *= sd; te *= td;
        }
        if (d->nlev > 0) {
            const float n = noise(&q->rng), v3 = n - s2, v1 = a1 * (s1 + g * v3), v2 = s2 + g * v1;
            s1 = 2.f * v1 - s1; s2 = 2.f * v2 - s2;
            x += (d->nhp ? n - k * v1 - v2 : v1 * k) * ne * d->nlev; ne *= nd;
            if (v->burst) { bt += isr; if (bt > .0105f) { bt = 0; v->burst--; ne = 1.f; } else if (v->burst) ne *= 1.f - isr * 260.f; }
        }
        bus[i] += sat(x * d->drive) * v->vel;
    }
    (void)sr; v->t = t; v->tf = tf; v->te = te; v->ne = ne; v->sw = sw; v->n1 = s1; v->n2 = s2; v->pe = bt; v->env = te > ne ? te : ne;
    if ((d->tlev <= 0 || te < .0008f) && (d->nlev <= 0 || ne < .0008f)) v->on = 0;
}

// one oscillator's tick added to buf at gain g; its phase back
static inline float SQ_HOT osc(int w, float p, float dt, float pw, float g, float *restrict buf) {
    const float idt = 1.f / dt, e = 1.f - dt;
    switch (w) {
    case SQ_SAW:
        for (int i = 0; i < SQ_TICK; i++) {
            p += dt; if (p >= 1.f) p -= 1.f;
            float y = 2.f * p - 1.f;
            if (p < dt) { const float t = p * idt; y -= t + t - t * t - 1.f; } else if (p > e) { const float t = (p - 1.f) * idt; y -= t * t + t + t + 1.f; }
            buf[i] += y * g;
        }
        break;
    case SQ_PULSE: {
        const float dc = 2.f * pw - 1.f;
        for (int i = 0; i < SQ_TICK; i++) {
            p += dt; if (p >= 1.f) p -= 1.f;
            float r = p + 1.f - pw; if (r >= 1.f) r -= 1.f;
            float y = (p < pw ? 1.f : -1.f) - dc;
            if (p < dt) { const float t = p * idt; y += t + t - t * t - 1.f; } else if (p > e) { const float t = (p - 1.f) * idt; y += t * t + t + t + 1.f; }
            if (r < dt) { const float t = r * idt; y -= t + t - t * t - 1.f; } else if (r > e) { const float t = (r - 1.f) * idt; y -= t * t + t + t + 1.f; }
            buf[i] += y * g;
        }
        break;
    }
    case SQ_TRI: for (int i = 0; i < SQ_TICK; i++) { p += dt; if (p >= 1.f) p -= 1.f; buf[i] += (4.f * fabsf(p - .5f) - 1.f) * g; } break;
    case SQ_SINE: for (int i = 0; i < SQ_TICK; i++) { p += dt; if (p >= 1.f) p -= 1.f; buf[i] += sine(p) * g; } break;
    default: break;
    }
    return p;
}

static void SQ_HOT synth(sq_t *q, sq_voice_t *v, float *bus) {
    const sq_patch_t *p = &q->patch[v->track];
    const float isr = q->isr, ticks = q->sr / SQ_TICK;
    for (int k = 0; k < SQ_BLOCK; k += SQ_TICK) {
        const float e0 = v->env;
        v->env = adsr(&p->amp, &v->stage, v->env, ticks); v->fenv = adsr(&p->flt, &v->fstage, v->fenv, ticks);
        if (!v->gate && v->env < .0006f) { v->on = 0; return; }
        if (v->pitch != v->target) { v->pitch += (v->target - v->pitch) * coef(p->glide, ticks); if (fabsf(v->pitch - v->target) < .01f) v->pitch = v->target; }
        v->lt += 1.f / ticks; v->lph += p->lfo / ticks; v->lph -= (float)(int)v->lph;
        const float depth = p->lfo_delay > 0 ? clampf(v->lt / p->lfo_delay - .3f, 0, 1) : 1.f, l = sine(v->lph) * depth;
        const float note = v->pitch + l * p->lfo_pitch + q->bend[v->track];
        // the filter: four one-pole stages with feedback, solved at each sample (zero delay)
        float fc = p->cut * q->cutmul[v->track] * exp2fast((note - 60.f) * (1.f / 12.f) * p->track + p->envf * v->fenv * (.5f + .5f * v->vel) + l * p->lfo_cut);
        fc = clampf(fc, 25.f, q->sr * .44f);
        const float w = 3.14159265f * fc * isr, w2 = w * w, g1 = w * (1.f + w2 * (.3333333f + w2 * (.1333333f + w2 * .12f)));
        const float G1 = g1 / (1.f + g1), kres = p->res * 4.1f;
        float G = v->g > 0 ? v->g : G1; const float dG = (G1 - G) * (1.f / SQ_TICK); v->g = G1;
        float amp = e0 * v->vel; const float da = (v->env * v->vel - amp) * (1.f / SQ_TICK);
        float s1 = v->s1, s2 = v->s2, s3 = v->s3, s4 = v->s4;
        float buf[SQ_TICK];
        if (p->type == SQ_SAMPLE) {
            const sq_sample_t *s = p->smp; const float inc = v->inc * exp2fast((l * p->lfo_pitch + q->bend[v->track]) * (1.f / 12.f));
            for (int i = 0; i < SQ_TICK; i++) {
                if (v->ipos + 2 >= v->end || (p->reverse && v->ipos <= (uint32_t)v->phs + 2)) { buf[i] = 0; if (v->gate) { v->gate = 0; v->stage = v->fstage = 3; } continue; }
                const float a = s->d[v->ipos], b = s->d[v->ipos + 1]; buf[i] = (a + (b - a) * v->pos) * (1.f / 32768.f);
                v->pos += inc; const int n = (int)v->pos; v->pos -= (float)n;
                if (p->reverse) v->ipos -= (uint32_t)n; else { v->ipos += (uint32_t)n; if (s->loop1 && v->ipos >= s->loop1) v->ipos -= s->loop1 - s->loop0; }
            }
        } else {
            const float f = n2f(note) * isr, f2 = n2f(note + p->semi2 + p->cent2 * .01f) * isr, f3 = p->uni > 0 ? n2f(note - p->uni * .01f) * isr : 0;
            const float pw = clampf(p->pw + p->pwm * l, .08f, .92f), m1 = 1.f - p->mix, m2 = p->mix;
            memset(buf, 0, sizeof buf);
            if (p->fm > 0) {
                const float dm = p->fm * v->fenv;
                for (int i = 0; i < SQ_TICK; i++) { v->ph2 += f2; if (v->ph2 >= 1.f) v->ph2 -= 1.f; v->ph1 += f; if (v->ph1 >= 1.f) v->ph1 -= 1.f; buf[i] = sine(v->ph1 + sine(v->ph2) * dm + 4.f); }
            } else { v->ph1 = osc(p->w1, v->ph1, f, pw, m1, buf); v->ph2 = osc(p->w2, v->ph2, f2, pw, m2, buf); }
            if (f3 > 0) v->ph3 = osc(p->w1, v->ph3, f3, pw, m1, buf);
            if (p->sub > 0) { float h = v->phs; const float fs = f * .5f, g = p->sub; for (int i = 0; i < SQ_TICK; i++) { h += fs; if (h >= 1.f) h -= 1.f; buf[i] += h < .5f ? g : -g; } v->phs = h; }
            if (p->noise > 0) for (int i = 0; i < SQ_TICK; i++) buf[i] += noise(&q->rng) * p->noise;
        }
        const float dr = p->drive;
        // what the loop needs of G, at both ends of the tick and straight between
        const float Ge = G1, den0 = 1.f / (1.f + kres * G * G * G * G), den1 = 1.f / (1.f + kres * Ge * Ge * Ge * Ge), dden = (den1 - den0) * (1.f / SQ_TICK);
        const float c4 = p->filter == SQ_LP4 ? 1.f + kres * .32f : p->filter == SQ_LP2 ? 0.f : -2.f, c2 = p->filter == SQ_LP4 ? 0.f : p->filter == SQ_LP2 ? 1.f + kres * .2f : 2.f;
        float den = den0, *restrict o = bus + k;
        for (int i = 0; i < SQ_TICK; i++) {
            const float S = (((s1 * G + s2) * G + s3) * G + s4) * (1.f - G), G2 = G * G, u0 = buf[i] * dr;
            const float u = sat(u0 - kres * (G2 * G2 * u0 + S) * den);
            float t = (u - s1) * G; const float y1 = t + s1; s1 = y1 + t;
            t = (y1 - s2) * G; const float y2 = t + s2; s2 = y2 + t;
            t = (y2 - s3) * G; const float y3 = t + s3; s3 = y3 + t;
            t = (y3 - s4) * G; const float y4 = t + s4; s4 = y4 + t;
            o[i] += (y4 * c4 + y2 * c2) * amp; amp += da; G += dG; den += dden;
        }
        v->s1 = s1; v->s2 = s2; v->s3 = s3; v->s4 = s4;
    }
}

// a track's six-operator notes; two chains of all-pass stages halve the rate of those made at twice it
static void SQ_HOT fmtrack(sq_t *q, int t) {
    static int32_t m1[SQ_BLOCK], m2[2 * SQ_BLOCK]; memset(m1, 0, sizeof m1); memset(m2, 0, sizeof m2);
    const sq_patch_t *p = &q->patch[t]; const float ticks = q->sr / SQ_TICK; const int tone = q->cutmul[t] == 1.f ? 0 : (int)(log2f(q->cutmul[t]) * 256.f);
    for (int k = 0; k < SQ_BLOCK; k += SQ_TICK) {
        fm_lfo_tick(&q->lfo[t], 1.f / ticks);
        for (int i = 0; i < SQ_VOICES; i++) {
            sq_voice_t *v = &q->v[i]; if (!v->on || v->track != t || v->dr) continue;
            if (v->pitch != v->target) { v->pitch += (v->target - v->pitch) * coef(p->glide, ticks); if (fabsf(v->pitch - v->target) < .01f) v->pitch = v->target; }
            const float l = fm_tick(&v->fm, &q->lfo[t], (v->pitch + (float)p->op6->tr - 24.f + q->bend[t]) * (1.f / 12.f) + 3.0313597f, q->wheel[t], tone, v->fm.n == SQ_TICK ? m1 + k : m2 + 2 * k);
            if (l < 0) v->on = 0; else v->env = l;
        }
    }
    float *s = q->ds[t], *b = q->bus[t];
    float a1 = s[0], a2 = s[1], a3 = s[2], b1 = s[3], b2 = s[4], b3 = s[5];
    for (int i = 0; i < SQ_BLOCK; i++) {
        const float x0 = (float)m2[2 * i] * (1.f / 134217728.f), x1 = (float)m2[2 * i + 1] * (1.f / 134217728.f);
        const float p1 = a1 + .12073212f * (x1 - a2), p2 = a2 + .66320202f * (p1 - a3), r1 = b1 + .39036219f * (x0 - b2), r2 = b2 + .89078683f * (r1 - b3);
        a1 = x1; a2 = p1; a3 = p2; b1 = x0; b2 = r1; b3 = r2;
        b[i] = p2 + r2 + (float)m1[i] * (1.f / 67108864.f);
    }
    s[0] = a1; s[1] = a2; s[2] = a3; s[3] = b1; s[4] = b2; s[5] = b3;
}

void SQ_HOT sq_block(sq_t *q, float out[SQ_BLOCK]) {
    uint16_t live = 0;
    for (int i = 0; i < SQ_VOICES; i++) if (q->v[i].on && !(live >> q->v[i].track & 1)) { live |= (uint16_t)(1 << q->v[i].track); memset(q->bus[q->v[i].track], 0, sizeof q->bus[0]); }
    for (int i = 0; i < SQ_VOICES; i++) if (q->v[i].on) { if (q->v[i].dr) drum(q, &q->v[i], q->bus[q->v[i].track]); else if (q->patch[q->v[i].track].type != SQ_FM) synth(q, &q->v[i], q->bus[q->v[i].track]); }
    for (int t = 0; t < SQ_TRACKS; t++) if (q->patch[t].type == SQ_FM && live >> t & 1) fmtrack(q, t);
    float dry[SQ_BLOCK] = {0}, sd[SQ_BLOCK] = {0}, sr[SQ_BLOCK] = {0}, sc[SQ_BLOCK] = {0}, dk[SQ_BLOCK];
    for (int k = 0; k < SQ_BLOCK; k += SQ_TICK) {
        const float d0 = q->duck; q->duck -= q->duck * q->duckdec;
        for (int i = 0; i < SQ_TICK; i++) dk[k + i] = d0 + (q->duck - d0) * ((float)i / SQ_TICK);
        const float a = q->psg * q->gain; q->psg *= q->psgdec;
        q->psgv[k / SQ_TICK] = a < .028f ? 15 : (uint8_t)clampf(-10.f * log10f(a) + .5f, 0, 15);
    }
    for (int t = 0; t < SQ_TRACKS; t++) {
        const sq_patch_t *p = &q->patch[t]; const float l = p->level * q->lev[t], ld = l * (p->dly * q->dlev[t] + q->throw_ * .5f), lr = l * p->rev;
        const float *b = q->bus[t];
        q->peak[t] *= .93f;
        if (l <= 0 || !(live >> t & 1)) continue;
        for (int i = 0; i < SQ_BLOCK; i += 4) { const float a = fabsf(b[i]) * l; if (a > q->peak[t]) q->peak[t] = a; }
        for (int i = 0; i < SQ_BLOCK; i++) {
            const float x = b[i] * (1.f - p->duck * dk[i]);
            if (p->fx_chorus) sc[i] += x * l; else dry[i] += x * l;
            sd[i] += x * ld; sr[i] += x * lr;
        }
    }
    // The chorus's line is its buffer, at any rate: only its taps' delays (from the rate) change the sound. (It was the
    // rate's 25 ms, and from 20,000 samples a second, a console at 176 T a sample, that ran past the buffer.)
    const uint32_t chn = SQ_MAXSR / 40;
    _Static_assert(SQ_MAXSR / 40 > SQ_MAXSR * 15 / 1000 * 1.4f, "the chorus's taps (13.3 ms at most) fit in its line up to 1.4 times SQ_MAXSR");
    for (int i = 0; i < SQ_BLOCK; i++) {
        // chorus: two taps swept against each other
        q->ch[q->chp] = sc[i]; q->chph += .55f * q->isr; if (q->chph >= 1.f) q->chph -= 1.f;
        const float m = sine(q->chph), d1 = q->sr * (.0095f + .0038f * m), d2 = q->sr * (.0095f - .0038f * m);
        float w = sc[i] * .7f;
        for (int j = 0; j < 2; j++) { const float d = j ? d2 : d1; const int n = (int)d; const float f = d - (float)n; uint32_t a = q->chp + chn - (uint32_t)n; if (a >= chn) a -= chn; const uint32_t b = a ? a - 1 : chn - 1; w += (q->ch[a] * (1.f - f) + q->ch[b] * f) * .55f; }
        if (++q->chp == chn) q->chp = 0;
        // echo, darker each time round
        float e = (float)q->dl[q->dlp] * (1.f / 32767.f); q->dlp1 += (e - q->dlp1) * .42f; q->dhp1 += (q->dlp1 - q->dhp1) * .03f; e = q->dlp1 - q->dhp1;
        q->dl[q->dlp] = (int16_t)(sat(sd[i] + e * q->dfb) * 32767.f); if (++q->dlp >= q->dln) q->dlp = 0;
        // reverb: four lines mixed into each other
        float r[4]; for (int j = 0; j < 4; j++) { const float y = q->rv[j][q->rvp[j]]; q->rvl[j] += (y - q->rvl[j]) * .55f; r[j] = q->rvl[j]; }
        const float h = (r[0] + r[1] + r[2] + r[3]) * .5f, in = (sr[i] + e * .25f * q->dmix) * .5f;
        for (int j = 0; j < 4; j++) { q->rv[j][q->rvp[j]] = in * (j & 1 ? -1.f : 1.f) + (r[j] - h) * q->rfb * -1.f; if (++q->rvp[j] >= q->rvn[j]) q->rvp[j] = 0; }
        float x = dry[i] + w + e * q->dmix + (r[0] + r[1] - r[2] - r[3]) * .6f * q->rmix;
        if (q->crush > 0) { q->hold += 1.f; if (q->hold >= 1.f + q->crush * 9.f) { q->hold = 0; q->holdv = x; } x = q->holdv; }
        // below 25 Hz off, a slow leveller, the top rounded
        q->hp += (x - q->hp) * (157.f * q->isr); x -= q->hp;
        const float a = fabsf(x * q->gain); q->comp += (a - q->comp) * (a > q->comp ? 300.f * q->isr : 7.f * q->isr);
        const float c = q->comp > .42f ? .42f / q->comp : 1.f;
        out[i] = sat(x * q->gain * (.35f + .65f * c));
    }
}
