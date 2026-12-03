#include "dac.h"
#include <math.h>
#include <string.h>
#ifndef SQ_HOT
#define SQ_HOT
#endif
#define EPS .001f
void dac_init(dac_t *d, const float amp[3][16], float per, float gap, float span) {
    memset(d, 0, sizeof *d); memcpy(d->amp, amp, sizeof d->amp);
    const float Z = 3579545.f, dt[3] = {gap / Z, gap / Z, (per - 2 * gap) / Z}, at[3] = {gap * .5f / per, gap * 1.5f / per, (per + 2 * gap) * .5f / per};
    for (int i = 0; i < 3; i++) {
        d->A[i] = d->B[i] = 1 - expf(-6.2831853f * 7000.f * dt[i]); d->W[i] = dt[i] * 20000.f; d->R[i] = (1 - d->B[i]) / d->B[i];
        float s = 0;                                        // the signal at the middle of each stretch
        for (int k = 0; k < 8; k++) { const float x = (float)k - 3.f - at[i], px = 3.14159265f * x, w = .5f + .5f * cosf(px / 4.2f); d->fir[i][k] = (fabsf(x) < 1e-4f ? 1.f : sinf(px) / px) * w; s += d->fir[i][k]; }
        for (int k = 0; k < 8; k++) d->fir[i][k] /= s;
    }
    for (int i = 0; i < 3; i++) { d->iA[i] = 1.f / d->A[i]; for (int v = 0; v <= DAC_MAP; v++) { int k = 15; while (k > 0 && amp[i][k - 1] <= (float)v / DAC_MAP) k--; d->map[i][v] = (uint8_t)k; } }
    d->span = span; d->lo = .16f; d->rest = d->lo; d->rel = expf(-(float)DAC_SUB * per / (Z * .30f));
    d->np = 1; for (int c = 0; c < 3; c++) { d->last[c] = 10; d->p[0].l[c] = amp[c][10]; } d->p[0].h = 0xAAAAAA; d->held = true;
}
void SQ_HOT dac_block(dac_t *d, const float in[DAC_N], uint8_t out[DAC_N][3]) {
    memmove(d->in, d->in + DAC_N, (DAC_LATE + 8) * sizeof(float));
    for (int i = 0; i < DAC_N; i++) d->in[DAC_LATE + 8 + i] = in[i] * d->span;
    // peaks of each stretch of DAC_SUB, from the one now playing to the newest
    float pk[(DAC_N + DAC_LATE) / DAC_SUB];
    for (int j = 0; j < (DAC_N + DAC_LATE) / DAC_SUB; j++) { float m = 0; for (int i = 0; i < DAC_SUB; i++) { const float a = fabsf(d->in[8 + j * DAC_SUB + i]); if (a > m) m = a; } pk[j] = m; }
    // silence: the volumes stay where they are, with none of the search's own hiss
    bool quiet = d->rest < d->lo + .004f; for (int j = 0; quiet && j < (DAC_N + DAC_LATE) / DAC_SUB; j++) quiet = pk[j] < .0006f;
    if (quiet) { for (int i = 0; i < DAC_N; i++) memcpy(out[i], d->last, 3); d->held = true; return; }
    if (d->held) { d->held = false; d->np = 1; d->p[0].s1 = d->p[0].s2 = d->p[0].cost = 0; d->p[0].h = 0; for (int i = 0; i < 2; i++) d->p[0].h = d->p[0].h << 12 | (uint32_t)(d->last[0] << 8 | d->last[1] << 4 | d->last[2]); for (int c = 0; c < 3; c++) d->p[0].l[c] = d->amp[c][d->last[c]]; }
    for (int j = 0; j < DAC_N / DAC_SUB; j++) {
        float need = d->lo;                                 // rise in time for what comes in the next 3 stretches, a third of the way each
        for (int k = 0; k <= 3; k++) { const float w = pk[j + k] * 1.10f + .03f, v = k == 0 ? w : d->rest + (w - d->rest) / (float)(k < 3 ? k + 0 : 3); if (w > d->rest && v > need) need = v; }
        float r1 = d->lo + (d->rest - d->lo) * d->rel; if (need > r1) r1 = need; if (r1 > 1.48f) r1 = 1.48f;
        const float r0 = d->rest, dr = (r1 - r0) * (1.f / DAC_SUB); d->rest = r1;
        for (int i = 0; i < DAC_SUB; i++) {
            const float *x = d->in + 1 + j * DAC_SUB + i, rest = r0 + dr * (float)i;
            for (int s = 0; s < 3; s++) {
                const float *f = d->fir[s]; float t = rest; for (int k = 0; k < 8; k++) t += x[k] * f[k];
                const float A = d->A[s], B = d->B[s], iA = d->iA[s], R = d->R[s], W = d->W[s], EW = EPS * W, *amp = d->amp[s]; const uint8_t *map = d->map[s];
                // each path's two levels round the one that would cancel its error, as (cost, state)
                float qc[DAC_BEAM * 2], q1[DAC_BEAM * 2], q2[DAC_BEAM * 2]; uint8_t qk[DAC_BEAM * 2]; int nq = 0;
                const int np = d->np;
                for (int p = 0; p < np; p++) {
                    const dac_path_t *a = &d->p[p]; const float s1 = a->s1, s2 = a->s2, oth = a->l[0] + a->l[1] + a->l[2] - a->l[s] - t;
                    const float want = s1 - (s2 * R + s1) * iA - oth;
                    int k = (int)(want * (float)DAC_MAP); k = k < 0 ? 0 : k > DAC_MAP ? DAC_MAP : k; k = map[k];       // amp[k] <= want < amp[k - 1], or nearly
                    if (k > 0 && amp[k - 1] <= want) k--;
                    if (k == 0) k = 1;
                    for (int m = k - 1; m <= k; m++) {
                        const float er = oth + amp[m], n1 = s1 + A * (er - s1), n2 = s2 + B * (n1 - s2);
                        q1[nq] = n1; q2[nq] = n2; qc[nq] = a->cost + W * n2 * n2 + EW * er * er; qk[nq++] = (uint8_t)m;
                    }
                }
                dac_path_t o[DAC_BEAM]; const int keep = nq < DAC_BEAM ? nq : DAC_BEAM;
                for (int b = 0; b < keep; b++) {
                    int m = 0; float c = qc[0]; for (int k = 1; k < nq; k++) if (qc[k] < c) { c = qc[k]; m = k; }
                    const dac_path_t *a = &d->p[m >> 1]; dac_path_t *w = &o[b];
                    w->s1 = q1[m]; w->s2 = q2[m]; w->cost = c; w->l[0] = a->l[0]; w->l[1] = a->l[1]; w->l[2] = a->l[2]; w->l[s] = amp[qk[m]]; w->h = a->h << 4 | qk[m]; qc[m] = 1e30f;
                }
                for (int b = 0; b < keep; b++) d->p[b] = o[b];
                d->np = keep;
            }
            // what went in 1 sample ago (h: 12 bits a sample) is decided now
            const uint32_t o = d->p[0].h >> 12 & 0xFFF; const float c0 = d->p[0].cost; int m = 0;
            for (int b = 0; b < d->np; b++) if ((d->p[b].h >> 12 & 0xFFF) == o) { d->p[m] = d->p[b]; d->p[m].cost -= c0; m++; }
            d->np = m; uint8_t *w = out[j * DAC_SUB + i]; w[0] = o >> 8; w[1] = o >> 4 & 15; w[2] = o & 15;
        }
    }
    memcpy(d->last, out[DAC_N - 1], 3);
}
