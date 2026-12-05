// rec.c -- your own song: its notes, undo, its file, and playing and recording it (rec.h)
#include "rec.h"
#include <math.h>
#include <string.h>

rec_song_t rec;
rec_player_t play;
static uint8_t *mem;                    // the notes, undo's pattern, the file
static int undo_pat = -1; static uint16_t undo_n[REC_TRACKS];

void rec_init(uint8_t *m) { mem = m; rec_new(); }
bool rec_ready(void) { return mem != NULL; }
rec_ev_t *rec_ev(int p, int t) { return (rec_ev_t *)(mem + ((uint32_t)(p * REC_TRACKS + t) * REC_MAX) * 6); }
static rec_ev_t *undo_ev(int t) { return (rec_ev_t *)(mem + REC_STORE + (uint32_t)t * REC_MAX * 6); }
uint8_t *rec_file_buf(void) { return mem + REC_STORE + REC_UNDO; }
int rec_len(int p) { return rec.bars[p] * REC_BAR; }
bool rec_empty(int p) { for (int t = 0; t < REC_TRACKS; t++) if (rec.n[p][t]) return false; return true; }

void rec_new(void) {
    if (play.on) rec_stop();
    memset(&rec, 0, sizeof rec);
    rec.bpm = 112; rec.swing = 10; rec.tidy = TIDY_FULL; rec.click = 1;
    for (int p = 0; p < REC_PATS; p++) { rec.bars[p] = 4; rec.times[p] = 1; }
    for (int t = 0; t < REC_TRACKS; t++) { rec.snd[t].level = 1; rec.snd[t].cut = 1; }       // (as a load makes them)
    rec.snd[0].kind = REC_BUILTIN; strcpy(rec.snd[0].name, "DRUMS");
    undo_pat = -1;
}

static bool before(const rec_ev_t *a, int at, int note) { return a->at < at || (a->at == at && a->note < note); }
int rec_find(int p, int t, int at) {
    const rec_ev_t *e = rec_ev(p, t); int lo = 0, hi = rec.n[p][t];
    while (lo < hi) { const int m = (lo + hi) / 2; if (e[m].at < at) lo = m + 1; else hi = m; }
    return lo;
}
bool rec_add(int p, int t, rec_ev_t x) {
    rec_ev_t *e = rec_ev(p, t); const int n = rec.n[p][t];
    int i = rec_find(p, t, x.at); while (i < n && before(&e[i], x.at, x.note)) i++;
    if (i < n && e[i].at == x.at && e[i].note == x.note) { e[i] = x; rec.changed = true; return true; }
    if (n == REC_MAX) return false;
    memmove(e + i + 1, e + i, (size_t)(n - i) * sizeof *e); e[i] = x; rec.n[p][t]++; rec.changed = true;
    return true;
}
void rec_del(int p, int t, int i) {
    rec_ev_t *e = rec_ev(p, t); const int n = rec.n[p][t]; if (i < 0 || i >= n) return;
    memmove(e + i, e + i + 1, (size_t)(n - i - 1) * sizeof *e); rec.n[p][t]--; rec.changed = true;
}
void rec_clear(int p, int t) { rec.n[p][t] = 0; rec.changed = true; }
void rec_copy(int from, int to) {
    if (from == to) return;
    for (int t = 0; t < REC_TRACKS; t++) { memcpy(rec_ev(to, t), rec_ev(from, t), rec.n[from][t] * sizeof(rec_ev_t)); rec.n[to][t] = rec.n[from][t]; }
    rec.bars[to] = rec.bars[from]; rec.changed = true;
}
void rec_snap(int p) {
    for (int t = 0; t < REC_TRACKS; t++) { memcpy(undo_ev(t), rec_ev(p, t), rec.n[p][t] * sizeof(rec_ev_t)); undo_n[t] = rec.n[p][t]; }
    undo_pat = p;
}
int rec_undo(void) {
    if (undo_pat < 0) return -1;
    rec_ev_t *const tmp = (rec_ev_t *)rec_file_buf(); const int p = undo_pat;      // (a track at a time, through the file's room)
    for (int t = 0; t < REC_TRACKS; t++) {
        const uint16_t a = rec.n[p][t], b = undo_n[t];
        memcpy(tmp, rec_ev(p, t), a * sizeof *tmp); memcpy(rec_ev(p, t), undo_ev(t), b * sizeof *tmp); memcpy(undo_ev(t), tmp, a * sizeof *tmp);
        rec.n[p][t] = b; undo_n[t] = a;
    }
    rec.changed = true; return p;
}
static bool same(const rec_sound_t *a, const rec_sound_t *b) {
    return a->kind == b->kind && (a->kind == REC_FM ? !memcmp(a->fm, b->fm, FM_PACKED) : a->index == b->index);
}
int rec_track_of(const rec_sound_t *s) { for (int t = 1; t < REC_TRACKS; t++) if (rec.snd[t].kind != REC_FREE && same(&rec.snd[t], s)) return t; return -1; }
int rec_free_track(void) {
    for (int t = 1; t < REC_TRACKS; t++) if (rec.snd[t].kind == REC_FREE) return t;
    for (int t = 1; t < REC_TRACKS; t++) {                                  // one whose notes are all gone
        bool any = false; for (int p = 0; p < REC_PATS && !any; p++) any = rec.n[p][t] != 0;
        if (any) continue;
        if (undo_pat >= 0 && undo_n[t]) undo_pat = -1;                      // (undo can't bring its notes back under another sound)
        return t;
    }
    return -1;
}

// ---- the file ------------------------------------------------------------------------------------------------
// "PFMSONG" 1, the settings, 16 patterns' bars and plays, 8 sounds of 160 bytes, 16 x 8 counts, the notes, a CRC-32.
// Little-endian; the floats as their bits.
static uint32_t crc32(const uint8_t *d, uint32_t n) {
    uint32_t c = 0xFFFFFFFFu;
    while (n--) { c ^= *d++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); }
    return ~c;
}
static uint8_t *w16(uint8_t *o, uint32_t v) { o[0] = (uint8_t)v; o[1] = (uint8_t)(v >> 8); return o + 2; }
static uint8_t *w32(uint8_t *o, uint32_t v) { return w16(w16(o, v & 0xFFFF), v >> 16); }
static uint32_t r16(const uint8_t *d) { return (uint32_t)(d[0] | d[1] << 8); }
static uint32_t r32(const uint8_t *d) { return r16(d) | r16(d + 2) << 16; }
static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float bitsf(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
#define SND_AT 48
#define CNT_AT (SND_AT + REC_TRACKS * 160)
_Static_assert(CNT_AT + REC_PATS * REC_TRACKS * 2 == REC_HEAD, "the header's size");

const uint8_t *rec_save(uint32_t *size) {
    uint8_t *const f = rec_file_buf(), *o = f; memset(f, 0, REC_HEAD);
    memcpy(o, "PFMSONG\1", 8); o += 8;
    o = w16(o, rec.bpm); *o++ = rec.swing; *o++ = rec.tidy; *o++ = rec.click; *o++ = rec.song; o += 2;
    memcpy(o, rec.bars, REC_PATS); memcpy(o + REC_PATS, rec.times, REC_PATS); o = f + SND_AT;
    for (int t = 0; t < REC_TRACKS; t++, o += 160) {
        const rec_sound_t *s = &rec.snd[t]; o[0] = s->kind; o[1] = s->index; o[2] = s->pads; o[3] = s->base;
        memcpy(o + 4, s->name, 10); w32(o + 16, fbits(s->level)); w32(o + 20, fbits(s->cut)); memcpy(o + 24, s->fm, FM_PACKED);
    }
    o = f + CNT_AT;
    for (int p = 0; p < REC_PATS; p++) for (int t = 0; t < REC_TRACKS; t++) o = w16(o, rec.n[p][t]);
    for (int p = 0; p < REC_PATS; p++) for (int t = 0; t < REC_TRACKS; t++) {
        const rec_ev_t *e = rec_ev(p, t);
        for (int i = 0; i < rec.n[p][t]; i++) { o = w16(o, e[i].at); *o++ = e[i].note; *o++ = e[i].vel; o = w16(o, e[i].len); }
    }
    o = w32(o, crc32(f, (uint32_t)(o - f)));
    *size = (uint32_t)(o - f); return f;
}

bool rec_load(const uint8_t *d, uint32_t n, const char *const *bi, int nbi) {
    if (n < REC_HEAD + 4 || memcmp(d, "PFMSONG\1", 8)) return false;
    uint32_t total = 0;
    for (int i = 0; i < REC_PATS * REC_TRACKS; i++) { const uint32_t c = r16(d + CNT_AT + 2 * i); if (c > REC_MAX) return false; total += c; }
    if (n != REC_HEAD + total * 6 + 4 || crc32(d, n - 4) != r32(d + n - 4)) return false;
    const uint32_t bpm = r16(d + 8); if (bpm < 40 || bpm > 250 || d[10] > 50 || d[11] > TIDY_OFF) return false;
    for (int p = 0; p < REC_PATS; p++) { const uint8_t b = d[16 + p], k = d[32 + p]; if ((b != 1 && b != 2 && b != 4 && b != 8) || k < 1 || k > 16) return false; }
    for (int t = 0; t < REC_TRACKS; t++) if (d[SND_AT + 160 * t] > REC_FM) return false;
    const uint8_t *e = d + REC_HEAD;
    for (int p = 0; p < REC_PATS; p++) for (int t = 0; t < REC_TRACKS; t++)
        for (uint32_t i = 0, c = r16(d + CNT_AT + 2 * (p * REC_TRACKS + t)); i < c; i++, e += 6)
            if (r16(e) >= 8 * REC_BAR || e[2] > 127 || (t == 0 && e[2] > 11) || !e[3] || e[3] > 127) return false;
    // it's a song: in it goes
    if (play.on) rec_stop();
    rec_new();
    rec.bpm = (uint16_t)bpm; rec.swing = d[10]; rec.tidy = d[11]; rec.click = d[12] != 0; rec.song = d[13] != 0;
    memcpy(rec.bars, d + 16, REC_PATS); memcpy(rec.times, d + 32, REC_PATS);
    for (int t = 1; t < REC_TRACKS; t++) {
        const uint8_t *o = d + SND_AT + 160 * t; rec_sound_t *s = &rec.snd[t];
        s->kind = o[0]; s->index = o[1]; s->pads = o[2]; s->base = o[3]; memcpy(s->name, o + 4, 10); s->name[10] = 0;
        s->level = bitsf(r32(o + 16)); s->cut = bitsf(r32(o + 20)); memcpy(s->fm, o + 24, FM_PACKED);
        if (!(s->level > 0 && s->level < 8)) s->level = 1;
        if (!(s->cut > .01f && s->cut < 100)) s->cut = 1;
        if (s->kind == REC_BUILTIN) {                                       // by its name, in case the list changes
            int k = -1; for (int i = 0; i < nbi && k < 0; i++) if (!strcmp(bi[i], s->name)) k = i;
            if (k < 0) k = s->index < nbi ? s->index : -1;
            if (k < 0) s->kind = REC_FREE; else s->index = (uint8_t)k;
        }
    }
    e = d + REC_HEAD;
    for (int p = 0; p < REC_PATS; p++) for (int t = 0; t < REC_TRACKS; t++) {
        rec_ev_t *x = rec_ev(p, t); const uint32_t c = r16(d + CNT_AT + 2 * (p * REC_TRACKS + t));
        for (uint32_t i = 0; i < c; i++, e += 6) { x[i].at = (uint16_t)r16(e); x[i].note = e[2]; x[i].vel = e[3]; x[i].len = (uint16_t)r16(e + 4); }
        rec.n[p][t] = (uint16_t)c;
    }
    rec.changed = false; return true;
}

// ---- playing it --------------------------------------------------------------------------------------------
static const rec_host_t *host;
static uint16_t cur[REC_TRACKS];                                            // each track's next note
static struct { uint8_t t, note; uint16_t left; } sounding[48]; static int nsounding;
static struct { uint8_t t, note, pat; uint16_t at; float abs; } held[16]; static int nheld;
static struct { int at, note; } skip[REC_TRACKS];                           // a note just recorded, not to play again at once

static float tick_len(void) {
    const float step = 60.f / (float)rec.bpm / 4.f * play.sr, sw = (float)rec.swing * .01f;
    if (play.counting) return step / REC_TPS;
    return step / REC_TPS * ((play.tick / REC_TPS) & 1 ? 1.f - sw : 1.f + sw);
}
void rec_seek(int t) { cur[t] = (uint16_t)rec_find(play.pat, t, play.tick); }
static void seek_all(void) { for (int t = 0; t < REC_TRACKS; t++) rec_seek(t); }
static void all_off(void) { for (int i = 0; i < nsounding; i++) host->off(sounding[i].t, sounding[i].note); nsounding = 0; }

void rec_play(const rec_host_t *h, int pat, bool count_in, float sr) {
    host = h; memset(&play, 0, sizeof play); nsounding = nheld = 0;
    play.on = true; play.counting = count_in; play.pat = pat; play.sr = sr;
    for (int t = 0; t < REC_TRACKS; t++) skip[t].at = -1;
    seek_all(); play.tl = tick_len(); play.left = 1;                        // (its first tick at once)
}
static void close_held(void);
void rec_stop(void) {
    if (!play.on) return;
    close_held(); play.on = play.recording = play.counting = false; all_off();
    if (host && host->moved) host->moved();
}
void rec_jump(int pat) { if (!play.on) return; play.pat = pat; play.pass = 0; if (!play.counting) seek_all(); if (host && host->moved) host->moved(); }
int rec_step(void) { return play.on && !play.counting && play.tick > 0 ? (play.tick - 1) / REC_TPS : -1; }

static int next_pat(int p) { for (int k = p + 1; k < REC_PATS; k++) if (!rec_empty(k)) return k; return -1; }
static void tick(void) {
    for (int i = 0; i < nsounding; ) if (--sounding[i].left == 0) { host->off(sounding[i].t, sounding[i].note); sounding[i] = sounding[--nsounding]; } else i++;
    if (play.counting) {
        if (play.tick % (4 * REC_TPS) == 0) host->click(play.tick == 0);
        if (++play.tick == REC_BAR) { play.counting = false; play.tick = 0; play.abs = 0; seek_all(); }
        return;
    }
    if (play.tick >= rec_len(play.pat)) {                                   // round again, or on to the next
        play.tick = 0;
        if (rec.song && ++play.pass >= rec.times[play.pat]) {
            const int nx = next_pat(play.pat);
            if (nx < 0) { rec_stop(); return; }
            play.pat = nx; play.pass = 0; if (host->moved) host->moved();
        }
        seek_all();
    }
    if (play.recording && rec.click && play.tick % (4 * REC_TPS) == 0) host->click(play.tick % REC_BAR == 0);
    for (int t = 0; t < REC_TRACKS; t++) {
        const rec_ev_t *e = rec_ev(play.pat, t); const int n = rec.n[play.pat][t];
        while (cur[t] < n && e[cur[t]].at <= play.tick) {
            const rec_ev_t x = e[cur[t]++];
            if (x.at != play.tick) continue;
            if (skip[t].at == x.at && skip[t].note == x.note) { skip[t].at = -1; continue; }
            if (x.len == 0 && t) continue;                                  // (being recorded: it's playing already)
            host->on(t, x.note, x.vel);
            if (t == 0 || !x.len) continue;
            for (int i = 0; i < nsounding; i++) if (sounding[i].t == t && sounding[i].note == x.note) { sounding[i] = sounding[--nsounding]; break; }
            if (nsounding == 48) { host->off(sounding[0].t, sounding[0].note); sounding[0] = sounding[--nsounding]; }
            sounding[nsounding].t = (uint8_t)t; sounding[nsounding].note = x.note; sounding[nsounding].left = x.len; nsounding++;
        }
    }
    play.tick++; play.abs += 1;
}
void rec_run(void) {
    if (!play.on) return;
    play.left -= 32;                                                        // (SQ_BLOCK)
    while (play.on && play.left <= 0) { tick(); play.tl = tick_len(); play.left += play.tl; }
}

// ---- recording ---------------------------------------------------------------------------------------------
static float now_pos(void) { const float f = play.left / play.tl; return play.counting ? (float)play.tick - f - REC_BAR : (float)play.tick - f; }
static float now_abs(void) { return play.counting ? now_pos() : play.abs - play.left / play.tl; }
static int tidy(float x, int min) {                                         // a time, or a length, as far as it's tidied
    const float s = roundf(x / REC_TPS) * REC_TPS;
    const float y = rec.tidy == TIDY_FULL ? s : rec.tidy == TIDY_HALF ? x + (s - x) * .5f : x;
    const int r = (int)lrintf(y); return r < min ? min : r;
}
void rec_record(bool on) { if (!on) close_held(); play.recording = on && play.on; }
void rec_note_on(int t, int note, int vel) {
    if (!play.on || !play.recording || !mem) return;
    const int len = rec_len(play.pat); int at = tidy(now_pos(), -1000000);
    if (at < 0) { if (at < -REC_TPS / 2) return; at = 0; }
    while (at >= len) at -= len;
    const rec_ev_t x = {(uint16_t)at, (uint8_t)note, (uint8_t)(vel < 1 ? 1 : vel > 127 ? 127 : vel), 0};
    if (!rec_add(play.pat, t, x)) return;
    if (!play.counting) rec_seek(t);
    int ahead = at - (play.counting ? play.tick - REC_BAR : play.tick); if (ahead < 0) ahead += len;
    if (ahead <= REC_TPS / 2) { skip[t].at = at; skip[t].note = note; }   // (it's sounding now, as it's played)
    if (t == 0) return;                                                     // (a drum has no length)
    for (int i = 0; i < nheld; i++) if (held[i].t == t && held[i].note == note) { held[i] = held[--nheld]; break; }
    if (nheld == 16) return;
    held[nheld].t = (uint8_t)t; held[nheld].note = (uint8_t)note; held[nheld].pat = (uint8_t)play.pat; held[nheld].at = (uint16_t)at; held[nheld].abs = now_abs(); nheld++;
}
static void finish(int i) {
    const int p = held[i].pat, t = held[i].t; int len = tidy(now_abs() - held[i].abs, rec.tidy == TIDY_FULL ? REC_TPS : 3);
    if (len > rec_len(p)) len = rec_len(p);
    rec_ev_t *e = rec_ev(p, t); const int n = rec.n[p][t];
    for (int k = rec_find(p, t, held[i].at); k < n && e[k].at == held[i].at; k++) if (e[k].note == held[i].note && !e[k].len) { e[k].len = (uint16_t)len; break; }
    held[i] = held[--nheld];
}
void rec_note_off(int t, int note) { for (int i = 0; i < nheld; i++) if (held[i].t == t && held[i].note == note) { finish(i); return; } }
static void close_held(void) { while (nheld) finish(nheld - 1); }
