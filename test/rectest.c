// rectest.c -- rec.c by itself: notes in order, undo, copy, clear, the file (and a broken one), and the player:
// when it plays each note, the count-in, the song going on through its patterns, and where a played note goes.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rec.h"

static uint8_t mem[REC_MEM];
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

// a host that writes down what it was told, with the tick it was told on
static struct { char kind; int t, note, at, pat; } got[4096]; static int ngot;
static int at_tick(void) { return play.tick; }
static void h_on(int t, int note, int vel) { (void)vel; got[ngot++] = (typeof(got[0])){'+', t, note, at_tick(), play.pat}; }
static void h_off(int t, int note) { got[ngot++] = (typeof(got[0])){'-', t, note, at_tick(), play.pat}; }
static void h_click(bool bar) { got[ngot++] = (typeof(got[0])){bar ? 'B' : 'c', 0, 0, at_tick(), play.pat}; }
static int moved;
static void h_moved(void) { moved++; }
static const rec_host_t host = {h_on, h_off, h_click, h_moved};
#define SR 22050.f
static float tick_samples(void) { return 60.f / (float)rec.bpm / 4.f * SR / REC_TPS; }
static void run_ticks(float n) { for (float s = n * tick_samples(); s > 0 && play.on; s -= 32) rec_run(); }

static void add(int p, int t, int at, int note, int len) { const rec_ev_t x = {(uint16_t)at, (uint8_t)note, 100, (uint16_t)len}; CHECK(rec_add(p, t, x)); }

int main(void) {
    rec_init(mem);
    CHECK(rec_ready() && rec.bpm == 112 && rec.bars[0] == 4 && rec.snd[0].kind == REC_BUILTIN);

    // in order of time, then note; the same time and note replaces
    add(0, 1, 96, 60, 12); add(0, 1, 0, 64, 12); add(0, 1, 96, 55, 12); add(0, 1, 0, 64, 24);
    rec_ev_t *e = rec_ev(0, 1);
    CHECK(rec.n[0][1] == 3 && e[0].at == 0 && e[0].len == 24 && e[1].at == 96 && e[1].note == 55 && e[2].note == 60);
    CHECK(rec_find(0, 1, 1) == 1 && rec_find(0, 1, 97) == 3);
    rec_del(0, 1, 1); CHECK(rec.n[0][1] == 2 && e[1].note == 60);
    for (int i = 0; i < REC_MAX; i++) add(0, 2, 200 + i, 40, 1);
    const rec_ev_t full = {1, 1, 1, 1}; CHECK(!rec_add(0, 2, full));         // a track holds REC_MAX
    rec_clear(0, 2); CHECK(rec.n[0][2] == 0);

    // undo swaps: again, it redoes
    rec_snap(0); add(0, 1, 48, 62, 12); CHECK(rec.n[0][1] == 3);
    CHECK(rec_undo() == 0 && rec.n[0][1] == 2);
    CHECK(rec_undo() == 0 && rec.n[0][1] == 3 && rec_ev(0, 1)[1].note == 62);
    rec_undo();

    // copy, with its bars; a track is free when no pattern (nor undo) has its notes
    rec.bars[0] = 2; rec_copy(0, 5); CHECK(rec.n[5][1] == 2 && rec.bars[5] == 2 && rec_ev(5, 1)[1].note == 60);
    rec.snd[1].kind = REC_BUILTIN; rec.snd[1].index = 3;
    for (int t = 2; t < REC_TRACKS; t++) rec.snd[t].kind = REC_BUILTIN, rec.snd[t].index = (uint8_t)(8 + t);
    rec_sound_t s = {0}; s.kind = REC_BUILTIN; s.index = 3; CHECK(rec_track_of(&s) == 1);
    CHECK(rec_free_track() == 2);                                              // (all named, but 2 has no notes)
    add(1, 2, 0, 50, 6); rec_snap(3);
    for (int t = 3; t < REC_TRACKS; t++) add(2, t, 0, 50, 6);
    CHECK(rec_free_track() == -1);
    rec_snap(1); rec_clear(1, 2); CHECK(rec_free_track() == 2 && rec_undo() == -1);   // (cleared everywhere: free, and undo can't refill it)

    // the file: back as it was, byte for byte; a broken one is refused and the song kept
    rec.bpm = 131; rec.swing = 22; rec.tidy = TIDY_HALF; rec.song = 1; rec.times[5] = 3;
    rec.snd[4].kind = REC_FM; memset(rec.snd[4].fm, 0x5A, FM_PACKED); strcpy(rec.snd[4].name, "MY BELL"); rec.snd[4].level = 1.5f;
    uint32_t n; const uint8_t *f = rec_save(&n); static uint8_t a[REC_FILE], b[REC_FILE]; memcpy(a, f, n);
    uint32_t total = 0; for (int p = 0; p < REC_PATS; p++) for (int t = 0; t < REC_TRACKS; t++) total += rec.n[p][t];
    CHECK(n == REC_HEAD + total * 6 + 4);
    const char *bi[16]; char names[16][12]; for (int i = 0; i < 16; i++) { snprintf(names[i], 12, "S%d", i); bi[i] = names[i]; }
    strcpy(rec.snd[1].name, "S3");
    f = rec_save(&n); memcpy(a, f, n);
    CHECK(rec_load(a, n, bi, 16));
    CHECK(rec.bpm == 131 && rec.swing == 22 && rec.tidy == TIDY_HALF && rec.song == 1 && rec.times[5] == 3 && !rec.changed);
    CHECK(rec.snd[4].kind == REC_FM && rec.snd[4].fm[7] == 0x5A && !strcmp(rec.snd[4].name, "MY BELL") && rec.snd[4].level == 1.5f);
    uint32_t n2; f = rec_save(&n2); memcpy(b, f, n2); CHECK(n2 == n && !memcmp(a, b, n));
    // a built-in sound is found by its name, though the list moved
    bi[3] = "OTHER"; bi[9] = "S3"; CHECK(rec_load(a, n, bi, 16) && rec.snd[1].index == 9);
    for (uint32_t k = 0; k < n; k += 97) { memcpy(b, a, n); b[k] ^= 4; CHECK(!rec_load(b, n, bi, 16)); }
    CHECK(!rec_load(a, n - 1, bi, 16) && !rec_load(a, 100, bi, 16));
    CHECK(rec.bpm == 131 && rec.n[5][1] == 2);                                 // (still the good one)

    // ---- the player ----
    rec_new(); rec.swing = 0; rec.bars[0] = 1;
    add(0, 0, 0, 0, 0); add(0, 0, 48, 1, 0); add(0, 1, 24, 60, 12); add(0, 1, 180, 62, 24);
    ngot = 0; rec_play(&host, 0, false, SR); run_ticks(REC_BAR * 2 + 1);
    // each note on its tick (the host is told as the tick plays), the long one going on past the pattern's end
    int seen = 0;
    for (int i = 0; i < ngot; i++) {
        if (got[i].kind == '+' && got[i].t == 1 && got[i].note == 60) { CHECK(got[i].at == 24); seen++; }
        if (got[i].kind == '-' && got[i].t == 1 && got[i].note == 60) CHECK(got[i].at == 36);
        if (got[i].kind == '-' && got[i].t == 1 && got[i].note == 62) CHECK(got[i].at == 12);        // 180 + 24, round again
    }
    CHECK(seen == 2);
    rec_stop(); CHECK(!play.on);

    // the count-in: four clicks (the first the bar's), then it starts at tick 0
    ngot = 0; rec_play(&host, 0, true, SR); rec_record(true); run_ticks(REC_BAR - 2);
    int clicks = 0; for (int i = 0; i < ngot; i++) if (got[i].kind == 'B' || got[i].kind == 'c') clicks++;
    CHECK(clicks == 4 && got[0].kind == 'B' && play.counting);
    // played a little early (2 ticks), it goes on the downbeat and isn't played twice; much earlier, it's dropped
    rec_note_on(1, 70, 100);
    run_ticks(1); CHECK(!play.counting);
    run_ticks(3); rec_note_off(1, 70);
    CHECK(rec.n[0][1] == 3 && rec_ev(0, 1)[0].at == 0 && rec_ev(0, 1)[0].note == 70 && rec_ev(0, 1)[0].len == 12);
    int twice = 0; for (int i = 0; i < ngot; i++) if (got[i].kind == '+' && got[i].note == 70) twice++;
    CHECK(twice == 0);
    // a drum a little late (4 ticks) at step 4 goes on step 4 (tick 48), and isn't played that pass
    run_ticks(48 - play.tick + 4); rec_note_on(0, 5, 90);
    CHECK(rec.n[0][0] == 3 && rec_ev(0, 0)[2].at == 48 && rec_ev(0, 0)[2].note == 5);
    rec_stop();
    rec_play(&host, 0, true, SR); rec_record(true); run_ticks(REC_BAR - 12); rec_note_on(0, 7, 90); CHECK(rec.n[0][0] == 3);
    rec_stop();

    // tidy off: where it was played
    rec.tidy = TIDY_OFF; rec_play(&host, 0, false, SR); rec_record(true); run_ticks(100); rec_note_on(0, 9, 90);
    CHECK(rec_find(0, 0, 0) == 0); { int k = 0; while (k < rec.n[0][0] && rec_ev(0, 0)[k].note != 9) k++; CHECK(k < rec.n[0][0] && rec_ev(0, 0)[k].at >= 98 && rec_ev(0, 0)[k].at <= 101); }
    rec_stop(); rec.tidy = TIDY_FULL;

    // the song: on through the patterns with notes (each its times), then it stops
    rec_new(); rec.song = 1; rec.swing = 0;
    for (int p = 0; p < 4; p++) rec.bars[p] = 1;
    add(0, 0, 0, 0, 0); add(2, 0, 0, 1, 0); rec.times[2] = 2; add(3, 0, 0, 2, 0);
    ngot = 0; moved = 0; rec_play(&host, 0, false, SR); run_ticks(REC_BAR * 6);
    char order[16] = ""; for (int i = 0; i < ngot; i++) if (got[i].kind == '+') { const size_t k = strlen(order); order[k] = (char)('A' + got[i].pat); order[k + 1] = 0; }
    CHECK(!strcmp(order, "ACCD") && !play.on);

    if (fails) { printf("rectest: %d FAILED\n", fails); return 1; }
    printf("rectest: ok\n"); return 0;
}
