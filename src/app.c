// app.c -- the instrument: what is played, the sounds, the picture and the list for the console
#include "app.h"
#include <math.h>
#include <string.h>

#include "dac.h"
#include "font8.h"
#include "logo.h"
#include "rec.h"
#include "song.h"

#if defined(__GNUC__) && !defined(__clang__)
#define HOT __attribute__((optimize("O3")))        // (the file is built for size: what runs every list, for speed)
#else
#define HOT
#endif
enum { UP = 1, RIGHT = 2, DOWN = 4, LEFT = 8, FIRE_L = 16, FIRE_R = 32 };      // cvinput.h's
enum { T_LIVE = SQ_LIVE, T_LIVE2, T_DRUM, T_SHOT };
enum { BLACK = 1, GREEN, LGREEN, DBLUE, LBLUE, DRED, CYAN, RED, LRED, DYELLOW, LYELLOW, DGREEN, MAGENTA, GRAY, WHITE };

static sq_t q;
static song_t s;
static dac_t d;
static bool tuned, have_samples;

// ---- the sounds: the song's, then banks of 32 FM ones -----------------------------
#define BANKS 66                        // the song's, our two, and the card's
static struct { const uint8_t *d; char name[13]; } bank[BANKS] = {{NULL, "PARROT FM"}, {fm_banks[0], "FM KEYS+BAND"}, {fm_banks[1], "FM STRANGE"}};
static int nbanks = 3, bk, sound;       // and which one is played
static int first = -1, mine = 3;        // the bank to start with, if not ours; and where the card's begin, in order of their names
static struct { char name[11]; uint8_t kind, base; } cur;
static bool chords;                     // the pads play chords with an FM sound
static int live = T_LIVE;               // its track: the two take turns, so the sound before rings out as it was
static fm_patch_t fmp[2]; static fm_loud_t lv; static bool levelling;

static int sounds(int b) { return bank[b].d ? 32 : song_nsounds; }
static void tidy(char *o, const char *t, int n) {                               // what the font has, and no spaces at the end
    int k = 0; for (; k < n && t[k]; k++) { char c = t[k] & 127; if (c >= 'a' && c <= 'z') c -= 32; o[k] = c < 32 || c > 95 ? ' ' : c; }
    while (k && o[k - 1] == ' ') k--; 
    o[k] = 0;
}
static void sound_name(char o[11], int b, int n) { if (bank[b].d) tidy(o, (const char *)bank[b].d + n * FM_PACKED + 118, 10); else tidy(o, song_sounds[n].name, 10); }
bool app_bank(const uint8_t *d, const char *name, int where) {
    static int last; if (nbanks == BANKS) return false;
    char t[13]; tidy(t, name, 12); int at = nbanks;
    if (where == BANK_NEXT) while (at > last + 1) { bank[at] = bank[at - 1]; at--; }
    if (where == BANK_SORT) while (at > mine && strcmp(bank[at - 1].name, t) > 0) { bank[at] = bank[at - 1]; at--; }
    bank[at].d = d; strcpy(bank[at].name, t); nbanks++; last = at;
    if (where == BANK_FIRST) { first = at; mine = nbanks; } else if (where == BANK_NEXT && at == mine && first >= 0 && mine == nbanks - 1) mine = nbanks;
    return true;
}

// ---- playing --------------------------------------------------------------------
static float cut, cutv = 1;             // the live sound's filter (an FM sound's brightness): octaves from its own, as a factor (smoothed)
static float dj, djv;                   // -1 low-pass ... 0 none ... 1 high-pass
static float bend, wheel;
static bool sustain;
static uint8_t pend[128];               // MIDI notes let go of while the pedal is down
static int8_t pad1 = -1, pad2 = -1;     // the keypads' pads, down now (0-11)
static uint8_t pad1n[4];                // and the notes pad1 started
enum { M_STOP, M_SONG1, M_SONG2, M_XMAS, M_JAM, M_MINE };
static int mode;                        // stopped, the demo's songs, or yours
enum { PG_MAIN, PG_SOUNDS, PG_SONG, PG_STEPS };
static int page;                        // the main screen, or a page (left fire held)
static int pat;                         // your song's pattern: the one shown, and the one PLAY starts
static bool stat, paged, named;         // to draw again: the status, the page, the tracks' names
static char msg[2][17]; static int msg_left;                                   // two lines where the status goes, for a while
static void copy16(char *o, const char *t) { int k = 0; for (; k < 16 && t && t[k]; k++) o[k] = t[k]; o[k] = 0; }
static void say(const char *a, const char *b) { copy16(msg[0], a); copy16(msg[1], b); msg_left = 330; stat = true; }     // (2 seconds)

// a pad is the phone's order: 1-9, *, 0, #
static int pad_of(int8_t key) { return key < 0 ? -1 : key == 0 ? 10 : key == 10 ? 9 : key == 11 ? 11 : key - 1; }
static const uint8_t chord[12][4] = {       // the pad sound's: the song's chords, and their neighbours
    {50, 53, 60, 64}, {46, 53, 57, 62}, {43, 53, 57, 58}, {45, 55, 62, 64}, {45, 55, 61, 64}, {53, 57, 60, 67},
    {52, 55, 60, 62}, {48, 55, 62, 64}, {50, 57, 60, 65}, {55, 58, 62, 65}, {57, 60, 64, 67}, {62, 65, 69, 76},
};
static const char *const chord_n[12] = {"DM9", "BB7", "GM9", "A4", "A7", "F9", "C9", "C", "DM7", "GM7", "AM7", "DM"};
static const char *const drum_n[12] = {"KICK", "SNAR", "CLAP", "HAT", "OPEN", "TOM1", "TOM2", "RIM", "CRSH", "HEY", "STAB", "SQWK"};

static int notes_of(int kind, int base, int up, int p, uint8_t n[4]) {
    static const uint8_t scale[5] = {0, 3, 5, 7, 10};                          // D F G A C: in tune with every chord of the song
    if (kind == SND_CHORDS) { for (int i = 0; i < 4; i++) n[i] = (uint8_t)(chord[p][i] + up); return 4; }
    n[0] = (uint8_t)(kind == SND_NOTES ? base + 12 * (p / 5) + scale[p % 5] + up : base + p);
    return 1;
}
static int pad_notes(int p, uint8_t n[4]) { return notes_of(cur.kind, cur.base, mode && mode != M_MINE ? s.tr : 0, p, n); }       // (the Christmas song is in F, and goes up to G)

static void drum_on(int p, float vel) {
    if (p < 9) { sq_on(&q, T_DRUM, 36 + p, vel); return; }
    if (!have_samples) return;
    static const uint8_t which[3] = {7, 6, 9}, note[3] = {60, 50, 60};          // "hey", the stab, the parrot
    const song_sound_t *o = &song_sounds[which[p - 9]];
    sq_off(&q, T_SHOT, -1);
    q.patch[T_SHOT] = *o->p; q.lev[T_SHOT] = o->level; q.cutmul[T_SHOT] = 1;
    sq_on(&q, T_SHOT, note[p - 9], vel);
}

// ---- your song's tracks: each has a sound, and plays on the engine's track of its number -------------------------
static fm_patch_t tfm[REC_TRACKS];
static bool has(const char *s, const char *w) {                 // (strstr is 1K of newlib)
    for (; *s; s++) { int i = 0; while (w[i] && s[i] == w[i]) i++; if (!w[i]) return true; }
    return false;
}
static int fm_setup(sq_patch_t *p, const fm_patch_t *f, const char *name, bool *is_low) {     // an FM sound's patch; the note pad 1 plays
    const bool low = has(name, "BASS") || has(name, "FRETLESS"); memset(p, 0, sizeof *p);
    p->type = SQ_FM; p->op6 = f; p->level = 1; p->duck = .12f; p->rev = low ? .03f : .24f; p->dly = low ? 0 : .14f;
    int base = 62; if (low) { base = 38; for (int t = f->tr - 24; t <= -12; t += 12) base += 12; }      // (a bass written an octave up isn't played lower still)
    *is_low = low; return base;
}
static bool demo(void) { return mode >= M_SONG1 && mode <= M_JAM; }
static void track_sound(int t) {                                                // a track's sound into the engine
    if (t <= 0 || t >= REC_TRACKS) return;
    const rec_sound_t *r = &rec.snd[t]; sq_patch_t np;
    if (r->kind == REC_FM) { fm_unpack(&tfm[t], r->fm); bool low; fm_setup(&np, &tfm[t], r->name, &low); }
    else if (r->kind == REC_BUILTIN && r->index < song_nsounds && song_sounds[r->index].kind != SND_DRUMS) { np = *song_sounds[r->index].p; np.duck *= .5f; }
    else return;
    sq_off(&q, t, -1);
    for (int i = 0; i < SQ_VOICES; i++) if (q.v[i].on && q.v[i].track == t && q.patch[t].type != np.type) q.v[i].on = 0;
    q.patch[t] = np; q.lev[t] = r->level; q.cutmul[t] = r->cut; q.bend[t] = 0; q.wheel[t] = 0;
}
static void live_sound(rec_sound_t *o) {                                       // what's played now, as a track's sound
    memset(o, 0, sizeof *o);
    if (bank[bk].d) { o->kind = REC_FM; memcpy(o->fm, bank[bk].d + sound * FM_PACKED, FM_PACKED); } else { o->kind = REC_BUILTIN; o->index = (uint8_t)sound; }
    strcpy(o->name, cur.name); o->pads = cur.kind; o->base = cur.base; o->level = q.lev[live]; o->cut = cutv;
}
static int live_track(void) {                   // while it records: the track what's played goes on (the one with its sound, or a free one)
    if (cur.kind == SND_DRUMS) return 0;
    rec_sound_t s; live_sound(&s);
    int t = rec_track_of(&s);
    if (t < 0) {
        t = rec_free_track(); if (t < 0) { say("NO FREE TRACK", "CLEAR ONE FIRST"); return -1; }
        rec.snd[t] = s; rec.changed = true; track_sound(t); named = true;
    }
    rec_sound_t *r = &rec.snd[t]; r->level = q.lev[live]; r->cut = cutv; r->pads = cur.kind; r->base = cur.base; q.lev[t] = r->level; q.cutmul[t] = r->cut;
    return t;
}
static void hit(int p, float vel) { drum_on(p, vel); rec_note_on(0, p, (int)(vel * 127.f)); }  // a drum played: it's recorded too, if it's recording

static int pad1t = -1;                  // the track pad1's notes are recorded on
static void live_off(void) {
    for (int i = 0; i < 4; i++) if (pad1n[i]) { sq_off(&q, live, pad1n[i]); if (pad1t >= 0) rec_note_off(pad1t, pad1n[i]); }
    memset(pad1n, 0, sizeof pad1n); pad1t = -1;
}
static void live_on(int p) {
    if (cur.kind == SND_DRUMS) { hit(p, .95f); return; }
    if (q.patch[live].type == SQ_SAMPLE && !have_samples) return;
    uint8_t n[4]; const int k = pad_notes(p, n);
    if (cur.kind == SND_SLICES) sq_off(&q, live, -1);
    pad1t = play.recording ? live_track() : -1;
    for (int i = 0; i < k; i++) { sq_on(&q, live, n[i], .9f); pad1n[i] = n[i]; if (pad1t >= 0) rec_note_on(pad1t, n[i], 115); }
}
#define FM_LOUD .15f                    // what fm_loud_run() would say of a sound at the song's level
static void pick_sound(int b, int n) {
    live_off(); sq_off(&q, live, -1); memset(pend, 0, sizeof pend);
    live = live == T_LIVE ? T_LIVE2 : T_LIVE;
    for (int i = 0; i < SQ_VOICES; i++) if (q.v[i].on && q.v[i].track == live) q.v[i].on = 0;
    bk = b; sound = n; cut = 0; cutv = 1; named = true; q.cutmul[live] = 1; q.wheel[live] = 0; levelling = false;
    sound_name(cur.name, b, n);
    if (bank[b].d) {
        fm_patch_t *const f = &fmp[live - T_LIVE]; fm_unpack(f, bank[b].d + n * FM_PACKED);
        bool low; const int base = fm_setup(&q.patch[live], f, cur.name, &low);
        cur.kind = chords && !low ? SND_CHORDS : SND_NOTES; cur.base = (uint8_t)base;
        q.lev[live] = .5f; fm_loud_start(&lv, f, base + 7, 114); levelling = true;
    } else {
        const song_sound_t *const o = &song_sounds[n]; cur.kind = o->kind; cur.base = o->base;
        if (o->kind != SND_DRUMS) { q.patch[live] = *o->p; q.patch[live].duck *= .5f; }
        q.lev[live] = o->level;
    }
}
static void level_run(void) {           // the FM sound's level, in the 10 to 15 lists after it's picked
    if (!levelling || !fm_loud_run(&lv, 11)) return;
    float g = FM_LOUD / (lv.loud + 1e-4f); g = g > 2.5f ? 2.5f : g < .18f ? .18f : g;
    q.lev[live] = cur.kind == SND_CHORDS ? g * .6f : g; levelling = false;
    if (play.recording) { rec_sound_t o; live_sound(&o); const int t = rec_track_of(&o); if (t >= 0) q.lev[t] = rec.snd[t].level = q.lev[live]; }
}
static void step_sound(int by) {        // the next one, on into the next bank
    int b = bk, n = sound + by;
    if (n < 0) { b = (b + nbanks - 1) % nbanks; n = sounds(b) - 1; } else if (n >= sounds(b)) { b = (b + 1) % nbanks; n = 0; }
    pick_sound(b, n);
}

// ---- your song, played: rec.c's player, and what PLAY and RECORD do ------------------------------------------------
static void h_on(int t, int note, int vel) {
    if (t == 0) { drum_on(note, (float)vel / 127.f); return; }
    if (q.patch[t].type == SQ_SAMPLE && !have_samples) return;
    if (rec.snd[t].pads == SND_SLICES) sq_off(&q, t, -1);                     // (a slice cuts off the one before, as when it's played)
    sq_on(&q, t, note, (float)vel / 127.f);
}
static void h_off(int t, int note) { if (t) sq_off(&q, t, note); }
static void h_click(bool bar) { sq_on(&q, T_DRUM, 36 + 7, bar ? .5f : .28f); }
static void h_moved(void) { if (!play.on && mode == M_MINE) mode = M_STOP; if (play.on) pat = play.pat; stat = paged = named = true; }
static const rec_host_t host = {h_on, h_off, h_click, h_moved};
static float bpm_now(void) { return mode == M_MINE ? (float)rec.bpm : demo() ? s.bpm : SONG_BPM; }
static void mine_start(bool recording) {
    if (demo()) song_stop(&s);
    mode = M_MINE; q.crush = 0;
    for (int t = 1; t < REC_TRACKS; t++) track_sound(t);
    sq_tempo(&q, (float)rec.bpm, .75f, .42f);
    if (recording) rec_snap(pat);
    rec_play(&host, pat, recording, q.sr); rec_record(recording);
    stat = paged = named = true;
}
static void rec_button(void) {                  // controller 2's left fire (a pad's L)
    if (!rec_ready()) { say("NO PSRAM:", "IT CAN'T RECORD"); return; }
    if (mode == M_MINE) { if (!play.recording) rec_snap(play.pat); rec_record(!play.recording); stat = true; return; }
    mine_start(true);
}
static void play_button(void) {                 // its right fire (R)
    if (!rec_ready()) { say("NO PSRAM:", "IT CAN'T RECORD"); return; }
    if (mode == M_MINE) rec_stop(); else mine_start(false);
}

static bool redraw, keys;               // the sound changed, or a key, and the screen hasn't
static uint32_t idle_lists;             // stopped, with nothing played or held: for saving by itself
static int8_t midit[128];               // the track a MIDI note is being recorded on, + 1
static int midi_down;                   // MIDI notes held
static void moff(int a) { if (midit[a]) { rec_note_off(midit[a] - 1, a); midit[a] = 0; } }
void app_usb(int state) {
    static bool asked;
    if (state == APP_USB_ASKING) { asked = true; say("ALLOW THE CART", "ON THE COMPUTER"); msg_left = 1 << 30; }
    else if (state == APP_USB_COMPUTER) say("COMPUTER MIDI:", "PARROT CART MIDI");
    else if (asked) say("NOT ALLOWED:", "USB HUB INSTEAD");
}

void app_midi(const uint8_t *m, int n) {
    if (!tuned || n < 1) return;
    idle_lists = 0;
    const uint8_t st = m[0] & 0xF0, ch = m[0] & 15, a = n > 1 ? m[1] & 127 : 0, b = n > 2 ? m[2] & 127 : 0;
    const float vel = .25f + .75f * (float)b / 127.f;
    if (ch == 9 && (st == 0x90 || st == 0x80)) {                                // channel 10: the drums
        static const int8_t gm[] = {0, 0, 7, 1, 2, 1, 5, 3, 5, 3, 5, 4, 6, 6, 8, 6};    // 35-50
        if (st == 0x90 && b && a >= 35 && a <= 50) hit(gm[a - 35], vel);
        else if (st == 0x90 && b && a >= 51 && a <= 59) hit(a & 1 ? 8 : 4, vel);
        return;
    }
    if (st == 0x90 && b) {
        if (cur.kind == SND_DRUMS) { hit(a % 12, vel); return; }
        if (q.patch[live].type == SQ_SAMPLE && !have_samples) return;
        pend[a] = 0; sq_on(&q, live, a, bank[bk].d ? (float)b / 127.f : vel); midi_down++;
        moff(a); if (play.recording) { const int t = live_track(); if (t >= 0) { rec_note_on(t, a, b); midit[a] = (int8_t)(t + 1); } }
    } else if (st == 0x80 || st == 0x90) {
        if (midi_down) midi_down--;
        if (sustain) pend[a] = 1; else { sq_off(&q, live, a); moff(a); }
    } else if (st == 0xE0) bend = ((float)(a | b << 7) - 8192.f) / 4096.f;
    else if (st == 0xC0) { if (a < sounds(bk)) { pick_sound(bk, a); redraw = true; } }
    else if (st == 0xB0) switch (a) {
        case 0: if (b < nbanks && b != bk) { pick_sound(b, 0); redraw = true; } break;                  // the bank, then the sound
        case 1: if (bank[bk].d) { wheel = (float)b / 127.f; break; }                                    // vibrato; the filter for the others
            cut = ((float)b - 64.f) / 64.f * 3.f; break;
        case 74: cut = ((float)b - 64.f) / 64.f * 3.f; break;
        case 64: sustain = b >= 64; if (!sustain) for (int i = 0; i < 128; i++) if (pend[i]) { pend[i] = 0; sq_off(&q, live, i); moff(i); } break;
        case 120: case 123: sq_off(&q, live, -1); for (int i = 0; i < 128; i++) moff(i); midi_down = 0; break;
        default: break;
    }
}

// ---- the whole mix: a filter, and the last bit over and over ----------------------
#define RING 8192
static int16_t *ring;                   // RING samples, in the PSRAM (no PSRAM: no repeat)
static uint32_t ringp, rlen, rpos, rat, rcount;
static bool rep;
static float f1, f2;
static HOT void mix_fx(float *x, int rate) {                                        // rate: 0 no repeat, else a fraction of a beat
    if (!ring) rate = 0;
    if (rate && !rep && s.steplen > 0) {
        rep = true; rcount = 0; rpos = 0;
        const float beat = 60.f / bpm_now() * q.sr;
        rlen = (uint32_t)(beat / (float)rate); if (rlen > RING - 600) rlen = RING - 600;
        rat = (ringp - rlen) & (RING - 1);
    } else if (!rate) rep = false;
    if (ring) for (int i = 0; i < APP_N; i++) {
        if (rep) {
            // a short fade at the seam, so it doesn't click
            float y = ring[(rat + rpos) & (RING - 1)] * (1.f / 32000.f); const uint32_t e = rlen - rpos, w = rpos < 48 ? rpos : e < 48 ? e : 48;
            y *= (float)w * (1.f / 48.f); x[i] = y;
            if (++rpos >= rlen) { rpos = 0; if (++rcount % 8 == 0 && rlen > 700) rlen /= 2; }     // held on, it speeds up
        } else { ring[ringp] = (int16_t)(x[i] * 32000.f); ringp = (ringp + 1) & (RING - 1); }
    }
    djv += (dj - djv) * .18f;
    if (fabsf(djv) < .02f) { f1 *= .5f; f2 *= .5f; return; }
    const float a = fabsf(djv), fc = djv < 0 ? 7500.f * powf(.018f, a) : 30.f * powf(90.f, a);
    const float g = tanf(3.14159f * fc / q.sr), k = 1.f / 1.5f, a1 = 1.f / (1.f + g * (g + k)), wet = a > .12f ? 1.f : a / .12f;
    for (int i = 0; i < APP_N; i++) {
        const float v3 = x[i] - f2, v1 = a1 * (f1 + g * v3), v2 = f2 + g * v1; f1 = 2.f * v1 - f1; f2 = 2.f * v2 - f2;
        float y = djv < 0 ? v2 : x[i] - k * v1 - v2; y = x[i] + (y - x[i]) * wet; x[i] = y > 1.f ? 1.f : y < -1.f ? -1.f : y;
    }
}

// ---- the picture: Graphics II as a bitmap, sent in the free writes ------------------
#define TABLE 6144
static uint8_t want[2 * TABLE] __attribute__((aligned(4))), shown[2 * TABLE] __attribute__((aligned(4)));
typedef uint32_t __attribute__((may_alias)) word_t;
static uint32_t cursor, refresh;
static bool sent = true;                // the console has all of want[]
static void put(int col, int row, int fg, int bg, const char *t) {
    for (; *t; t++, col++) {
        if (col < 0 || col > 31) continue;
        const int c = *t >= 32 && *t < 96 ? *t - 32 : 31, at = (row * 32 + col) * 8;
        memcpy(want + at, font8[c], 8); memset(want + TABLE + at, fg << 4 | bg, 8);
    }
}
static void arrow(int col, int row, int right) {                                 // (the font has no < or >)
    static const uint8_t l[8] = {0x04, 0x0C, 0x1C, 0x3C, 0x1C, 0x0C, 0x04, 0}, r[8] = {0x20, 0x30, 0x38, 0x3C, 0x38, 0x30, 0x20, 0};
    memcpy(want + (row * 32 + col) * 8, right ? r : l, 8); memset(want + TABLE + (row * 32 + col) * 8, LYELLOW << 4 | BLACK, 8);
}
static void field(int col, int row, int w, int fg, int bg, const char *t) { char b[33]; int n = 0; for (; n < w && t[n]; n++) b[n] = t[n]; for (; n < w; n++) b[n] = ' '; b[n] = 0; put(col, row, fg, bg, b); }
static void title(void) {
    for (int r = 0; r < 2; r++) for (int i = 0; i < LOGO_W * 8; i++) { const int at = ((1 + r) * 32 + 1) * 8 + i; want[at] = logo[r][i]; want[TABLE + at] = (uint8_t)(logo_fg[i / 8 >= LOGO_FM][r * 8 + (i & 7)] << 4 | BLACK); }
}
static void num(char *o, uint32_t v) { char t[12]; int n = 0; do t[n++] = (char)('0' + v % 10); while (v /= 10); while (n) *o++ = t[--n]; *o = 0; }

#define SCOPE_ROW 3
#define METER_ROW 8
#define SOUND_ROW 13
#define SCOPE_ROWS 5
static HOT void scope(const float *x, int n, int half) {                            // n: 256 and some, to find a place to start; a half of it at a time
    static int a, py; static float keep[128];
    if (!half) { a = 0; for (int i = 1; i < n - 256; i++) if (x[i - 1] < 0 && x[i] >= 0) { a = i; break; } memcpy(keep, x + a + 128, sizeof keep); py = -1; }
    const float *const s = half ? keep : x + a;
    for (int r = 0; r < SCOPE_ROWS; r++) memset(want + ((SCOPE_ROW + r) * 32 + 16 * half) * 8, 0, 128);
    uint8_t *w = want + SCOPE_ROW * 256; const int H = SCOPE_ROWS * 8; int left = 1100;
    for (int i = 0; i < 128; i++) {
        const int c = 128 * half + i; int y = (int)((float)H * .5f - s[i] * (float)H * .62f); y = y < 0 ? 0 : y >= H ? H - 1 : y;
        int y0 = py < 0 ? y : py < y ? py + 1 : py > y ? y : y, y1 = py > y ? py - 1 : y; if (y1 < y0) y1 = y0;
        if ((left -= y1 - y0 + 1) < 0) y0 = y1 = y;                              // (a wave that's all noise would take too long)
        for (int k = y0; k <= y1; k++) w[(k / 8 * 32 + c / 8) * 8 + (k & 7)] |= (uint8_t)(0x80 >> (c & 7));
        py = y;
    }
}
static const char *const track_n[8] = {"DRUMS", "BASS", "PAD", "PLUCK", "LEAD", "VOICE", "BREAK", "STAB"};
static HOT void meter(int t) {
    float pk = q.peak[t]; if (t == 0 && !demo()) pk = q.peak[T_DRUM] > q.peak[T_SHOT] ? q.peak[T_DRUM] : q.peak[T_SHOT];       // (your song's drums are the live ones)
    const int col = t < 4 ? 7 : 23, row = METER_ROW + (t & 3); float l = pk > .004f ? 1.f + log10f(pk) * .55f : 0;
    const int px = l <= 0 ? 0 : l >= 1 ? 64 : (int)(l * 64.f);
    for (int c = 0; c < 8; c++) { const int n = px - c * 8; const uint8_t b = n >= 8 ? 0xFF : n <= 0 ? 0 : (uint8_t)(0xFF00 >> n);
        uint8_t *w = want + (row * 32 + col + c) * 8; for (int y = 1; y < 6; y++) w[y] = b & 0xEE; w[6] = 0x11; }
}
static void pads(void) {                                                        // the two keypads, as they are
    static const char *const name[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#"};
    static const char *const nn[12] = {"C", "C#", "D", "EB", "E", "F", "F#", "G", "AB", "A", "BB", "B"};
    const int kind = cur.kind;
    for (int p = 0; p < 12; p++) {
        char t[8]; uint8_t n[4]; const bool on = pad1 == p, on2 = pad2 == p;
        t[0] = name[p][0]; t[1] = 0;
        if (kind == SND_CHORDS) strcpy(t, chord_n[p]);
        else if (kind == SND_DRUMS) strcpy(t, drum_n[p]);
        else if (kind == SND_SLICES) { strcpy(t, "CUT"); num(t + 3, (uint32_t)p + 1); }
        else { pad_notes(p, n); t[1] = ' '; strcpy(t + 2, nn[n[0] % 12]); }
        const int row = 17 + p / 3;
        field(1 + 5 * (p % 3), row, 4, on ? BLACK : (p ^ p / 3) & 1 ? LYELLOW : WHITE, on ? LYELLOW : DBLUE, t);
        field(17 + 5 * (p % 3), row, 4, on2 ? BLACK : (p ^ p / 3) & 1 ? LYELLOW : WHITE, on2 ? LYELLOW : DRED, drum_n[p]);
    }
}
static void count(char *o, int a, int b) { num(o, (uint32_t)a); strcat(o, "/"); num(o + strlen(o), (uint32_t)b); }
static void sound_row(void) {
    arrow(0, SOUND_ROW, 0); field(2, SOUND_ROW, 10, WHITE, BLACK, cur.name); arrow(12, SOUND_ROW, 1);
    field(14, SOUND_ROW, 5, GRAY, BLACK, bank[bk].d ? "TONE" : "FILT");
    const int at = (int)lrintf((cut + 3.f) / 6.f * 91.f);
    for (int c = 0; c < 12; c++) {
        uint8_t *w = want + (SOUND_ROW * 32 + 19 + c) * 8; memset(w, 0, 8); w[3] = w[4] = 0xFF; if (c == 5) w[2] = w[5] = 1; if (c == 6) w[2] = w[5] = 0x80;
        for (int x = at; x < at + 4; x++) if (x / 8 == c) for (int y = 0; y < 7; y++) w[y] |= (uint8_t)(0x80 >> (x & 7));
        memset(want + TABLE + (SOUND_ROW * 32 + 19 + c) * 8, CYAN << 4 | BLACK, 8);
    }
    char t[12]; field(2, SOUND_ROW + 1, 12, LBLUE, BLACK, bank[bk].name); count(t, sound + 1, sounds(bk)); field(15, SOUND_ROW + 1, 6, GRAY, BLACK, t);
}
#define LIST_ROW 8
static void sound_list(void) {                                                  // a bank's sounds: three columns of 11
    char t[12]; arrow(0, LIST_ROW, 0); arrow(31, LIST_ROW, 1);
    field(2, LIST_ROW, 13, LYELLOW, BLACK, bank[bk].name); strcpy(t, "BANK "); count(t + 5, bk + 1, nbanks); field(19, LIST_ROW, 11, GRAY, BLACK, t);
    for (int i = 0; i < 33; i++) {
        const int c = i / 11 * 11, r = LIST_ROW + 1 + i % 11; const bool on = i == sound;
        t[0] = 0; if (i < sounds(bk)) sound_name(t, bk, i);
        field(c, r, 10, on ? BLACK : WHITE, on ? LYELLOW : i < sounds(bk) ? DBLUE : BLACK, t);
    }
}
static int beat_now(void) {
    if (mode == M_MINE) return play.counting ? (play.tick > 0 ? (play.tick - 1) / (4 * REC_TPS) : 0) : rec_step() >= 0 ? rec_step() / 4 % 4 : -1;
    return mode ? song_beat(&s) : -1;
}
static void status(void) {
    if (msg_left > 0) { field(16, 1, 16, LYELLOW, BLACK, msg[0]); field(16, 2, 16, WHITE, BLACK, msg[1]); return; }
    static const char *const m[6] = {"STOPPED", "SONG 1", "SONG 2", "XMAS", "JAM", "MY SONG"};
    const bool mine = mode == M_MINE;
    field(16, 1, 16, mine && play.recording ? LRED : mine && play.counting ? LYELLOW : mode ? LGREEN : LRED, BLACK, mine && play.counting ? "COUNT" : mine && play.recording ? "REC" : m[mode]);
    char t[12] = "";
    if (mine) { const int st = rec_step() < 0 ? 0 : rec_step(); t[0] = (char)('A' + play.pat); t[1] = ' '; num(t + 2, (uint32_t)(st / 16 + 1)); strcat(t, "."); num(t + strlen(t), (uint32_t)(st / 4 % 4 + 1)); }
    field(16, 2, 8, WHITE, BLACK, mine ? t : mode == M_JAM ? "PLAY ON" : mode ? song_part(&s) : "");
    const int b = beat_now();
    for (int i = 0; i < 4; i++) put(24 + i * 2, 1, i == b ? (i ? LYELLOW : LRED) : DBLUE, BLACK, "O");
    num(t, (uint32_t)bpm_now()); strcat(t, " BPM"); field(24, 2, 8, GRAY, BLACK, t);
}

// ---- the pages: SONG (your song's settings, and its file) and STEPS (its notes) --------------------------------------
static const char *const note_n[12] = {"C", "C#", "D", "EB", "E", "F", "F#", "G", "AB", "A", "BB", "B"};
static const uint8_t track_c[8] = {LRED, LYELLOW, LGREEN, CYAN, LRED, LYELLOW, LGREEN, CYAN};
static void note_name(char *o, int n) { strcpy(o, note_n[n % 12]); if (!o[1]) { o[1] = (char)('0' + (n / 12 + 9) % 10); o[2] = 0; } }   // D3, F#
static bool same_name(const char *a, const char *b) { for (; *a && *b; a++, b++) if ((*a & ~32) != (*b & ~32)) return false; return *a == *b; }
static char songs[48][REC_NAME + 1]; static int nsongs;                      // the card's, A to Z
static uint32_t song_top; static bool songs_over;                               // the highest SONGn on the card; more than 48 there
static void add_song(const char *n) {
    if (strlen(n) > 4 && !memcmp(n, "SONG", 4)) {
        uint32_t k = 0; const char *d = n + 4; while (*d >= '0' && *d <= '9' && k < 100000) k = k * 10 + (uint32_t)(*d++ - '0');
        if (!*d && k > song_top) song_top = k;
    }
    for (int i = 0; i < nsongs; i++) if (same_name(songs[i], n)) return;
    if (nsongs == 48) songs_over = true;
    if (nsongs == 48 || strlen(n) > REC_NAME) return;
    int at = nsongs; while (at > 0 && strcmp(songs[at - 1], n) > 0) { strcpy(songs[at], songs[at - 1]); at--; }
    strcpy(songs[at], n); nsongs++;
}
static const char *new_name(void) {                                            // SONG1, SONG2...: the first the card doesn't have
    static char t[REC_NAME + 1];
    // (when the list can't show them all: past them all)
    for (uint32_t k = songs_over ? song_top + 1 : 1; ; k++) { strcpy(t, "SONG"); num(t + 4, k); bool used = false; for (int i = 0; i < nsongs && !used; i++) used = same_name(songs[i], t); if (!used) return t; }
}
static bool song_used(void) {
    for (int t = 1; t < REC_TRACKS; t++) if (rec.snd[t].kind != REC_FREE) return true;
    for (int p = 0; p < REC_PATS; p++) if (rec.n[p][0]) return true;
    return false;
}
static void track_names(void) {                                                    // the meters': the demo's tracks, or your song's
    const bool mine = mode == M_MINE || (mode == M_STOP && song_used()); int lt = -1;
    if (mine) { if (cur.kind == SND_DRUMS) lt = 0; else { rec_sound_t o; live_sound(&o); lt = rec_track_of(&o); } }
    for (int t = 0; t < 8; t++) field(t < 4 ? 1 : 17, METER_ROW + (t & 3), 6, t == lt ? LYELLOW : GRAY, BLACK, !mine ? track_n[t] : rec.snd[t].kind ? rec.snd[t].name : "-");
}

enum { I_PAT, I_BARS, I_TIMES, I_PLAY, I_TEMPO, I_SWING, I_TIDY, I_CLICK, I_COPY, I_CLEAR, I_UNDO, I_SAVE, I_SAVENEW, I_LOAD, I_NEW, I_N };
static const char *const item_n[I_N] = {"PATTERN", "BARS", "PLAYS", "PLAY", "TEMPO", "SWING", "TIDY TIMING", "CLICK", "COPY IT TO", "CLEAR TRACK", "UNDO", "SAVE", "SAVE AS NEW", "LOAD", "NEW SONG"};
#define ITEMS 11                        // rows of them on the page
static int item, item_top, copy_to = 1, clear_t, load_k, sure = -1, sure_left;  // sure: an action that wants a second press
static void item_value(int i, char *v) {
    v[0] = 0;
    switch (i) {
    case I_PAT: v[0] = (char)('A' + pat); v[1] = 0; if (rec_empty(pat)) strcat(v, "  EMPTY"); break;
    case I_BARS: num(v, rec.bars[pat]); break;
    case I_TIMES: num(v, rec.times[pat]); strcat(v, rec.times[pat] == 1 ? " TIME" : " TIMES"); break;
    case I_PLAY: strcpy(v, rec.song ? "THE SONG" : "THIS PATTERN"); break;
    case I_TEMPO: num(v, rec.bpm); strcat(v, " BPM"); break;
    case I_SWING: num(v, rec.swing); break;                                    // (0 to 40: the font has no %)
    case I_TIDY: strcpy(v, rec.tidy == TIDY_FULL ? "FULL" : rec.tidy == TIDY_HALF ? "HALF" : "OFF"); break;
    case I_CLICK: strcpy(v, rec.click ? "ON" : "OFF"); break;
    case I_COPY: v[0] = (char)('A' + copy_to); v[1] = 0; if (!rec_empty(copy_to)) strcat(v, "  USED"); break;
    case I_CLEAR: strcpy(v, rec.snd[clear_t].kind ? rec.snd[clear_t].name : "-"); break;
    case I_SAVE: strcpy(v, rec.name[0] ? rec.name : new_name()); break;
    case I_SAVENEW: strcpy(v, new_name()); break;
    case I_LOAD: strcpy(v, nsongs ? songs[load_k] : "NO SONGS YET"); break;
    default: break;
    }
}
static bool changeable(int i) { return i <= I_CLEAR || i == I_LOAD; }
static void song_page(void) {
    char t[24];
    field(0, 8, 32, LYELLOW, BLACK, ""); put(1, 8, LYELLOW, BLACK, rec.name[0] ? rec.name : "A NEW SONG");
    if (rec.changed) put(22, 8, GRAY, BLACK, "NOT SAVED");
    for (int r = 0; r < ITEMS; r++) {
        const int i = item_top + r, row = 9 + r; const bool on = i == item;
        field(0, row, 32, WHITE, BLACK, "");
        if (i >= I_N) continue;
        field(1, row, 11, on ? BLACK : WHITE, on ? LYELLOW : BLACK, item_n[i]);
        item_value(i, t); field(15, row, 15, on ? WHITE : LBLUE, BLACK, t);
        if (on && changeable(i)) { arrow(13, row, 0); arrow(31, row, 1); }
    }
}
static int ct, cs;                      // the steps page's cursor: a track, and a step of the pattern
#define GRID_ROW 10
static void ruler(void) {                                                       // the bar's beats, and the step playing
    const int bar = cs / 16, at = mode == M_MINE && play.pat == pat ? rec_step() : -1;
    for (int k = 0; k < 16; k++) {
        char c[3] = ". "; if (k % 4 == 0) c[0] = (char)('1' + k / 4);
        const bool here = at == bar * 16 + k;
        put(2 * k, GRID_ROW - 1, here ? BLACK : k % 4 ? GRAY : WHITE, here ? LGREEN : BLACK, c);
    }
}
static void grid_row(int t) {                                                   // a track's notes in the bar: two letters a step
    const int b0 = cs / 16 * REC_BAR, row = GRID_ROW + t, n = rec_ready() ? rec.n[pat][t] : 0;
    struct { uint8_t n, a, b; bool held; } c[16]; memset(c, 0, sizeof c);
    const rec_ev_t *e = rec_ready() ? rec_ev(pat, t) : NULL;
    for (int i = 0; i < n; i++) {
        const int a = e[i].at, end = a + (t ? e[i].len : 1);
        if (a >= b0 + REC_BAR) break;
        if (end <= b0) continue;
        if (a >= b0) { const int k = (a - b0) / REC_TPS; if (c[k].n == 0) c[k].a = e[i].note; else if (c[k].n == 1) c[k].b = e[i].note; if (c[k].n < 255) c[k].n++; }
        for (int k = a < b0 ? 0 : (a - b0) / REC_TPS + 1; k < 16 && b0 + k * REC_TPS < end; k++) c[k].held = true;
    }
    static const char drum_l[] = "KSCHOLMRXYBQ";
    for (int k = 0; k < 16; k++) {
        char o[4] = ". "; int fg = GRAY, bg = BLACK;
        if (c[k].n) {
            fg = BLACK; bg = track_c[t];
            if (t == 0) { o[0] = drum_l[c[k].a % 12]; o[1] = c[k].n == 2 ? drum_l[c[k].b % 12] : c[k].n > 2 ? '+' : ' '; }
            else if (c[k].n == 1) note_name(o, c[k].a);
            else { o[0] = note_n[c[k].a % 12][0]; o[1] = '+'; }
        } else if (c[k].held) { o[0] = o[1] = '-'; fg = track_c[t]; }
        if (t == ct && cs / 16 * 16 + k == cs) { fg = BLACK; bg = WHITE; }
        o[2] = 0; put(2 * k, row, fg, bg, o);
    }
}
static void steps_info(void) {                                                  // the track, and what starts on the step
    char t[33]; const int row = GRID_ROW + 8;
    field(0, row, 32, WHITE, BLACK, "");
    field(1, row, 10, track_c[ct], BLACK, ct == 0 ? "DRUMS" : rec.snd[ct].kind ? rec.snd[ct].name : "-");
    if (ct && !rec.snd[ct].kind) { strcpy(t, "KEYPAD: "); strcat(t, cur.kind == SND_DRUMS ? "-" : cur.name); field(12, row, 20, GRAY, BLACK, t); return; }
    t[0] = 0; const int a = cs * REC_TPS;
    if (rec_ready()) { const rec_ev_t *e = rec_ev(pat, ct);
        for (int i = rec_find(pat, ct, a); i < rec.n[pat][ct] && e[i].at < a + REC_TPS && strlen(t) < 16; i++) {
            char nm[8]; if (ct == 0) strcpy(nm, drum_n[e[i].note % 12]); else note_name(nm, e[i].note);
            if (t[0]) strcat(t, " ");
            strcat(t, nm);
        } }
    field(12, row, 20, WHITE, BLACK, t);
}
static void steps_page(void) {
    char t[33] = "PATTERN "; const int len = rec_len(pat) / REC_TPS;
    if (cs >= len) cs = 0;
    t[8] = (char)('A' + pat); t[9] = 0; strcat(t, "   BAR "); num(t + strlen(t), (uint32_t)(cs / 16 + 1)); strcat(t, " OF "); num(t + strlen(t), rec.bars[pat]);
    field(0, 8, 32, LYELLOW, BLACK, ""); put(1, 8, LYELLOW, BLACK, t);
    ruler(); for (int k = 0; k < 8; k++) grid_row(k);
    steps_info();
}

static void tabs(void) {
    static const char *const n[3] = {"SOUNDS", "SONG", "STEPS"};
    field(0, 23, 32, GRAY, BLACK, " HOLD LEFT:");
    for (int i = 0, c = 12; i < 3; c += (int)strlen(n[i]) + 2, i++) put(c, 23, page == PG_SOUNDS + i ? BLACK : WHITE, page == PG_SOUNDS + i ? LYELLOW : BLACK, n[i]);
}
static void bottom(void) {
    if (page == PG_MAIN) {
        field(0, 21, 32, GRAY, BLACK, " L       R        L     R");              // (controller 1's fires, then 2's)
        put(3, 21, WHITE, BLACK, "DEMOS"); put(11, 21, WHITE, BLACK, "REPEAT"); put(20, 21, WHITE, BLACK, "REC"); put(26, 21, WHITE, BLACK, "PLAY");
        field(0, 22, 32, GRAY, BLACK, " HOLD LEFT FIRE"); put(16, 22, WHITE, BLACK, "THE PAGES");
        field(0, 23, 32, LRED, BLACK, have_samples ? "" : "NO PSRAM: THE SAMPLES ARE OFF");
        return;
    }
    static const char *const a1[3] = {"CHOOSE", "CHOOSE, CHANGE", "MOVE"};
    field(0, 21, 11, GRAY, BLACK, " STICK"); field(11, 21, 21, WHITE, BLACK, a1[page - PG_SOUNDS]);
    if (page != PG_SONG) { put(18, 21, GRAY, BLACK, "KEYPAD"); put(25, 21, WHITE, BLACK, page == PG_SOUNDS ? "PLAY" : "PUT IN"); }
    field(0, 22, 11, GRAY, BLACK, " LEFT FIRE"); field(11, 22, 21, WHITE, BLACK, "BACK");
    const char *r = page == PG_SONG ? "DO IT" : page == PG_STEPS ? "TAKE OUT" : bank[bk].d ? chords ? "NOTES" : "CHORDS" : NULL;
    if (r) { put(18, 22, GRAY, BLACK, "RIGHT"); put(24, 22, WHITE, BLACK, r); }
    tabs();
}

static void middle(void) {                                                      // under the wave: the meters, the sound and the keypads, or a page
    memset(want + METER_ROW * 256, 0, 16 * 256); memset(want + TABLE + METER_ROW * 256, WHITE << 4 | BLACK, 16 * 256);
    if (page == PG_SOUNDS) sound_list();
    else if (page == PG_SONG) song_page();
    else if (page == PG_STEPS) steps_page();
    else {
        static const uint8_t mc[8] = {LRED, LYELLOW, LGREEN, CYAN, LRED, LYELLOW, LGREEN, CYAN};
        for (int t = 0; t < 8; t++) { memset(want + TABLE + ((METER_ROW + (t & 3)) * 32 + (t < 4 ? 7 : 23)) * 8, mc[t] << 4 | DBLUE, 64); for (int c = 0; c < 8; c++) { uint8_t *k = want + TABLE + ((METER_ROW + (t & 3)) * 32 + (t < 4 ? 7 : 23) + c) * 8; k[0] = k[7] = k[6] = BLACK << 4 | BLACK; } }
        track_names(); put(1, 16, LBLUE, BLACK, "CONTROLLER 1"); put(17, 16, LRED, BLACK, "CONTROLLER 2");
        sound_row(); pads();
    }
    bottom();
}
static void picture_start(void) {
    memset(want + TABLE, WHITE << 4 | BLACK, TABLE);
    for (int i = 0; i < 2 * TABLE; i++) shown[i] = (uint8_t)~want[i];
    title();
    static const uint8_t sc[SCOPE_ROWS] = {LRED, LYELLOW, LGREEN, LYELLOW, LRED};
    for (int r = 0; r < SCOPE_ROWS; r++) memset(want + TABLE + (SCOPE_ROW + r) * 256, sc[r] << 4 | BLACK, 256);
    sound_name(cur.name, 0, 0); cur.base = song_sounds[0].base; middle(); status();
}

// ---- the card: main.c saves and loads, once the sound is quiet ------------------------------------------------------
static app_job_t job; static int job_state, quiet, save_wait;                  // job_state: 0 none, 1 getting quiet, 2 ready, 3 main.c has it
static const char *bi[32]; static int nbi;                                      // the built-in sounds' names, for a song's file
static void start_job(int kind, const char *name) {
    if (!rec_ready() || job_state) return;
    if (mode == M_MINE) rec_stop(); else if (demo()) { song_stop(&s); mode = M_STOP; }
    live_off(); for (int t = 0; t < SQ_TRACKS; t++) sq_off(&q, t, -1);
    memset(&job, 0, sizeof job); job.kind = kind; copy16(job.name, name); strcat(job.name, ".PFM");
    job_state = 1; quiet = 0; sure = -1;
    say(kind == APP_JOB_SAVE ? "SAVING" : "LOADING", name); msg_left = 1 << 30;
}
const app_job_t *app_job(void) {
    if (job_state != 2) return NULL;
    job_state = 3;
    if (job.kind == APP_JOB_SAVE) job.data = rec_save(&job.size); else { job.buf = rec_file_buf(); job.max = REC_FILE; }
    return &job;
}
static const char *err_n(int r) { return r == APP_NO_CARD ? "NO CARD" : r == APP_FULL ? "THE CARD IS FULL" : r == APP_GONE ? "IT ISN'T THERE" : r == APP_CHECK ? "READ BACK WRONG" : "THE CARD SAID NO"; }
void app_job_done(int r) {
    if (job_state != 3) return;
    char stem[REC_NAME + 1]; copy16(stem, job.name); char *dot = strchr(stem, '.'); if (dot) *dot = 0;
    const char *ext = strchr(job.name, '.');
    job_state = 0; quiet = 0; msg_left = 0;
    if (job.kind == APP_JOB_SAVE) {
        if (r >= 0) { strcpy(rec.name, stem); rec.changed = false; add_song(stem); say("SAVED", stem); }
        else { say("NOT SAVED:", err_n(r)); save_wait = 60 * 160; }
    } else if (r > 0 && rec_load(job.buf, (uint32_t)r, bi, nbi)) {
        strcpy(rec.name, stem); pat = 0; cs = 0; say("LOADED", stem);
        if (ext && same_name(ext, ".NEW")) rec.changed = true;                 // (its spare copy: saved again whole)
    }
    else if (ext && same_name(ext, ".PFM")) { strcpy(job.name + (ext - job.name), ".NEW"); job_state = 1; say("LOADING", "ITS SPARE COPY"); msg_left = 1 << 30; return; }   // (a save cut off leaves one)
    else say("NOT LOADED:", r < 0 ? err_n(r) : "IT ISN'T A SONG");
    stat = paged = named = true;
}
void app_song_file(const char *name) { add_song(name); }
bool app_song_open(const uint8_t *d, uint32_t n, const char *name) {
    if (!rec_ready() || !rec_load(d, n, bi, nbi)) return false;
    copy16(rec.name, name); add_song(rec.name); return true;
}
uint8_t *app_song_buf(uint32_t *max) { *max = REC_FILE; return rec_ready() ? rec_file_buf() : NULL; }

// ---- controller 1's stick, left fire and right fire -------------------------------------------------------------------
#define AFTER 54                        // lists: a third of a second
static bool again;                      // a key is down and the sound changed: play it again, once its level is known
static void choose(int b, int n) { pick_sound(b, n); again = pad1 >= 0; redraw = true; }
static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void song_change(int i, int d) {                                         // the stick's left and right on the song page
    static const uint8_t bars[4] = {1, 2, 4, 8};
    switch (i) {
    case I_PAT: pat = (pat + d + REC_PATS) % REC_PATS; cs = 0; if (mode == M_MINE) rec_jump(pat); break;
    case I_BARS: { int k = 0; while (k < 3 && bars[k] != rec.bars[pat]) k++; rec.bars[pat] = bars[(k + d + 4) % 4]; rec.changed = true; break; }
    case I_TIMES: rec.times[pat] = (uint8_t)((rec.times[pat] - 1 + d + 16) % 16 + 1); rec.changed = true; break;
    case I_PLAY: rec.song = !rec.song; rec.changed = true; break;
    case I_TEMPO: rec.bpm = (uint16_t)clampi(rec.bpm + d, 40, 250); rec.changed = true; if (mode == M_MINE) sq_tempo(&q, (float)rec.bpm, .75f, .42f); stat = true; break;
    case I_SWING: rec.swing = (uint8_t)clampi(rec.swing + d, 0, 40); rec.changed = true; break;
    case I_TIDY: rec.tidy = (uint8_t)((rec.tidy + d + 3) % 3); rec.changed = true; break;
    case I_CLICK: rec.click = !rec.click; rec.changed = true; break;
    case I_COPY: copy_to = (copy_to + d + REC_PATS) % REC_PATS; if (copy_to == pat) copy_to = (copy_to + d + REC_PATS) % REC_PATS; break;
    case I_CLEAR: clear_t = (clear_t + d + REC_TRACKS) % REC_TRACKS; break;
    case I_LOAD: if (nsongs) load_k = (load_k + d + nsongs) % nsongs; break;
    default: break;
    }
    sure = -1;
}
static bool confirm(int i, const char *a, const char *b) { if (sure == i) { sure = -1; return true; } sure = i; sure_left = 400; say(a, b); return false; }
static void song_act(int i) {                                                   // its right fire
    char t[17] = "PATTERN "; 
    switch (i) {
    case I_COPY:
        t[8] = (char)('A' + copy_to); t[9] = 0;
        if (!rec_empty(copy_to) && !confirm(i, "AGAIN TO COPY", t)) break;
        rec_snap(copy_to); rec_copy(pat, copy_to); if (mode == M_MINE && play.pat == copy_to) rec_jump(copy_to);
        say("COPIED TO", t); break;
    case I_CLEAR:
        if (!rec.n[pat][clear_t]) { say("NOTHING THERE", "TO CLEAR"); break; }
        if (!confirm(i, "AGAIN TO CLEAR", clear_t ? rec.snd[clear_t].name : "DRUMS")) break;
        rec_snap(pat); rec_clear(pat, clear_t); if (mode == M_MINE && play.pat == pat) rec_seek(clear_t);
        say("CLEARED", clear_t ? rec.snd[clear_t].name : "DRUMS"); break;
    case I_UNDO: {
        const int p = rec_undo(); if (p < 0) { say("NOTHING TO UNDO", ""); break; }
        if (mode == M_MINE && play.pat == p) rec_jump(p);
        t[8] = (char)('A' + p); t[9] = 0; say("UNDONE IN", t); named = true; break;
    }
    case I_SAVE: start_job(APP_JOB_SAVE, rec.name[0] ? rec.name : new_name()); break;
    case I_SAVENEW: start_job(APP_JOB_SAVE, new_name()); break;
    case I_LOAD: if (!nsongs) break; if (rec.changed && !confirm(i, "NOT SAVED: AGAIN", "TO LOAD ANYWAY")) break; start_job(APP_JOB_LOAD, songs[load_k]); break;
    case I_NEW: if (rec.changed && !confirm(i, "NOT SAVED: AGAIN", "FOR A NEW ONE")) break; rec_new(); pat = cs = 0; say("A NEW SONG", ""); named = true; break;
    default: break;
    }
}
static uint8_t aud[4]; static int naud, audt;                                   // what a key on the steps page plays, to hear it
static void aud_off(void) { for (int i = 0; i < naud; i++) sq_off(&q, audt, aud[i]); naud = 0; }
static void put_in(int p) {                                                     // the steps page's keypad: notes in at the cursor
    if (!rec_ready()) { say("NO PSRAM:", "NO SONGS"); return; }
    const int a = cs * REC_TPS, len = rec_len(pat);
    if (ct == 0) {                                                              // a drum: in, or out again if it's there
        rec_snap(pat); rec_ev_t *e = rec_ev(pat, 0); bool had = false;
        for (int i = rec_find(pat, 0, a); i < rec.n[pat][0] && e[i].at < a + REC_TPS; i++) if (e[i].note == p) { rec_del(pat, 0, i); had = true; break; }
        if (!had) { const rec_ev_t x = {(uint16_t)a, (uint8_t)p, 115, 0}; rec_add(pat, 0, x); drum_on(p, .9f); }
    } else {
        rec_sound_t *r = &rec.snd[ct];
        if (r->kind == REC_FREE) {                                              // a free track takes the sound being played
            if (cur.kind == SND_DRUMS) { say("DRUMS GO ON", "THE DRUMS TRACK"); return; }
            live_sound(r); rec.changed = true; named = true;
        }
        rec_snap(pat);
        uint8_t n[4]; const int k = notes_of(r->pads, r->base, 0, p, n);
        // out with what starts on the step; the notes before end there; these last to the next (a bar at most)
        rec_ev_t *e = rec_ev(pat, ct); int i = rec_find(pat, ct, a);
        while (i < rec.n[pat][ct] && e[i].at < a + REC_TPS) rec_del(pat, ct, i);
        int nx = i < rec.n[pat][ct] ? e[i].at : len; if (nx - a > REC_BAR) nx = a + REC_BAR;
        for (int j = 0; j < i; j++) if (e[j].at + e[j].len > a) e[j].len = (uint16_t)(a - e[j].at);
        for (int j = 0; j < k; j++) { const rec_ev_t x = {(uint16_t)a, n[j], 100, (uint16_t)(nx - a)}; rec_add(pat, ct, x); }
        if (!demo()) { track_sound(ct); audt = ct; naud = k; for (int j = 0; j < k; j++) { aud[j] = n[j]; sq_on(&q, ct, n[j], .8f); } }
        cs = (cs + 1) % (len / REC_TPS);
    }
    rec.changed = true;
    if (mode == M_MINE && play.pat == pat) rec_seek(ct);
}
static void take_out(void) {                                                    // its right fire: what starts on the step, out
    if (!rec_ready()) return;
    const int a = cs * REC_TPS; int i = rec_find(pat, ct, a);
    if (i >= rec.n[pat][ct] || rec_ev(pat, ct)[i].at >= a + REC_TPS) return;
    rec_snap(pat);
    while (i < rec.n[pat][ct] && rec_ev(pat, ct)[i].at < a + REC_TPS) rec_del(pat, ct, i);
    if (mode == M_MINE && play.pat == pat) rec_seek(ct);
}
static void controls(uint8_t held) {
    static uint8_t was; static int fl, rep; const uint8_t down = held & (uint8_t)~was; was = held;
    // left fire: let go of soon, the demo songs (on a page, back); held, the pages, one after another
    if (down & FIRE_L) fl = 1;
    else if (fl && held & FIRE_L) { if (++fl > AFTER) { fl = 0; page = page == PG_MAIN || page == PG_STEPS ? PG_SOUNDS : page + 1; sure = -1; middle(); } }
    else if (fl) {
        fl = 0;
        if (page != PG_MAIN) { page = PG_MAIN; middle(); }
        else if (mode == M_MINE) rec_stop();
        else { static const uint8_t w[5] = {0, SONG_SONG, SONG_FM, SONG_XMAS, SONG_JAM}; mode = (mode + 1) % 5; if (mode) song_start(&s, &q, w[mode]); else song_stop(&s); }
        stat = named = true;
    }
    // the stick: once, then over and over while it's held
    const uint8_t st = held & 15; uint8_t go = down & 15; if (!st || go) rep = 0; else if (++rep >= AFTER) { go = st; rep -= 16; }
    if (page == PG_SOUNDS) {
        int b = bk, n = sound; const int k = sounds(bk);
        if (go & (UP | DOWN)) { const int c = n / 11 * 11, rows = k - c < 11 ? k - c : 11; n = c + (n - c + (go & UP ? rows - 1 : 1)) % rows; }
        else if (go & LEFT) { if (n >= 11) n -= 11; else { b = (b + nbanks - 1) % nbanks; const int m = sounds(b); n += (m - 1) / 11 * 11; if (n >= m) n = m - 1; } }
        else if (go & RIGHT) { if (n / 11 < (k - 1) / 11) { n += 11; if (n >= k) n = k - 1; } else { b = (b + 1) % nbanks; n %= 11; } }
        if (b != bk || n != sound) choose(b, n);
        if (down & FIRE_R && bank[bk].d) { chords = !chords; choose(bk, sound); }
        return;
    }
    if (page == PG_SONG) {
        if (go & (UP | DOWN)) { item = (item + (go & UP ? I_N - 1 : 1)) % I_N; if (item < item_top) item_top = item; if (item >= item_top + ITEMS) item_top = item - ITEMS + 1; sure = -1; paged = true; }
        else if (go & (LEFT | RIGHT) && changeable(item)) { song_change(item, go & RIGHT ? 1 : -1); paged = true; }
        if (down & FIRE_R) { song_act(item); paged = true; }
        return;
    }
    if (page == PG_STEPS) {
        const int len = rec_len(pat) / REC_TPS; if (cs >= len) cs = 0;
        if (go & UP) ct = (ct + 7) % 8;
        if (go & DOWN) ct = (ct + 1) % 8;
        if (go & LEFT) cs = (cs + len - 1) % len;
        if (go & RIGHT) cs = (cs + 1) % len;
        if (down & FIRE_R) take_out();
        if (go || down & FIRE_R) paged = true;
        return;
    }
    if (go & (LEFT | RIGHT)) { step_sound(go & RIGHT ? 1 : -1); again = pad1 >= 0; redraw = true; }
    if (held & (UP | DOWN)) { cut += held & UP ? .022f : -.022f; cut = cut > 3 ? 3 : cut < -3 ? -3 : cut; }
}

// ---- the list -------------------------------------------------------------------------
static uint32_t names;                  // of the name table and its sprite end, sent first: 768 and 1
static uint32_t lists;
static uint8_t noise = 15;              // the noise channel's attenuation, as the list left it
typedef struct { uint8_t port, data; } free_t;

// the picture's changed bytes in the free writes, then bytes it already has (a byte the
// console misread doesn't stay), n of them; w: where they go
static HOT int picture(free_t *const *w, int n) {
    int k = 0;
#define OUT(p, v) (w[k]->port = (p), w[k]->data = (uint8_t)(v), k++)
    if (names < 768) {                                                          // cell n shows tile n, so it's a bitmap
        OUT(0xBF, names); OUT(0xBF, (0x1800 + names) >> 8 | 0x40);
        while (k < n && names < 768) { OUT(0xBE, names); names++; }
        return k;
    }
    uint32_t seen = 0;
    while (n - k >= 4) {
        while (seen < 2 * TABLE) {
            if (!(cursor & 31) && 2 * TABLE - seen >= 32) {                     // (32 at a time: nearly all of it is as it was)
                const word_t *a = (const word_t *)(want + cursor), *b = (const word_t *)(shown + cursor);
                if (!((a[0] ^ b[0]) | (a[1] ^ b[1]) | (a[2] ^ b[2]) | (a[3] ^ b[3]) | (a[4] ^ b[4]) | (a[5] ^ b[5]) | (a[6] ^ b[6]) | (a[7] ^ b[7]))) { cursor += 32; seen += 32; if (cursor == 2 * TABLE) cursor = 0; continue; }
            }
            if (want[cursor] != shown[cursor]) break;
            seen++; if (++cursor == 2 * TABLE) cursor = 0;
        }
        uint32_t at, end; bool fresh = seen < 2 * TABLE; sent = !fresh;
        if (fresh) at = cursor; else { at = refresh; refresh = (refresh + (uint32_t)(n - k - 2)) % (2 * TABLE); }
        end = at < TABLE ? TABLE : 2 * TABLE;
        const uint32_t v = at < TABLE ? at : 0x2000 + at - TABLE;
        OUT(0xBF, v); OUT(0xBF, v >> 8 | 0x40);
        uint32_t same = 0;
        while (k < n && at < end && same < 3) { same = want[at] == shown[at] && fresh ? same + 1 : 0; OUT(0xBE, want[at]); shown[at] = want[at]; at++; }
        if (fresh) { seen += at - cursor; cursor = at == 2 * TABLE ? 0 : at; }
    }
    return k;
#undef OUT
}

_Static_assert(REC_MEM + RING * 2 <= APP_MEM, "app_start's mem has room for the songs and the repeat");
HOT void app_list(const app_in_t *in, uint8_t list[APP_LIST]) {
    static float sx[APP_N * 3];
    static float x[APP_N]; static uint8_t a[APP_N][3]; uint8_t nz[APP_N / SQ_TICK];          // (static: the stack is 4K)
    memset(x, 0, sizeof x);
    memset(nz, 15, sizeof nz);
    if (tuned) {
        // what is played (nothing, while the card is busy)
        const app_in_t none = {0, 0, -1, -1, 0, 0}; const app_in_t *const n = job_state ? &none : in;
        controls(n->held1);
        const int p1 = pad_of(n->key1), p2 = pad_of(n->key2);
        if (p1 != pad1) { live_off(); aud_off(); pad1 = (int8_t)p1; again = false; if (p1 >= 0) { if (page == PG_STEPS) put_in(p1); else live_on(p1); } keys = true; if (page == PG_STEPS) paged = true; }
        if (p2 != pad2) { pad2 = (int8_t)p2; if (p2 >= 0) hit(p2, .95f); keys = true; }
        // controller 2's fires (and a pad's L and R): RECORD and PLAY
        static uint8_t was2; const uint8_t f2 = (uint8_t)((n->held2 & (FIRE_L | FIRE_R)) | (n->extra & 1 ? FIRE_L : 0) | (n->extra & 2 ? FIRE_R : 0)), d2 = f2 & (uint8_t)~was2; was2 = f2;
        if (d2 & FIRE_L) rec_button();
        if (d2 & FIRE_R) play_button();
        level_run(); if (again && !levelling) { again = false; if (pad1 >= 0) live_on(pad1); }
        cutv += (exp2f(bank[bk].d ? cut * .5f : cut) - cutv) * .2f; q.cutmul[live] = cutv; q.bend[live] = bend; q.wheel[live] = wheel;
        dj = n->held2 & UP ? 1.f : n->held2 & DOWN ? -1.f : n->dj;
        dj *= .93f; q.throw_ = n->held2 & (LEFT | RIGHT) ? 1.f : 0.f;
        const int rate = n->held1 & FIRE_R && page == PG_MAIN ? 2 : 0;
        // your song saves itself: stopped, with notes in it, after 5 seconds with nothing played or held
        if (!job_state && mode == M_STOP && rec.changed && rec_ready() && !save_wait && !n->held1 && !n->held2 && !n->extra && pad1 < 0 && pad2 < 0 && !sustain && !midi_down && song_used()) {
            if (++idle_lists > 5 * 160) { idle_lists = 0; start_job(APP_JOB_SAVE, rec.name[0] ? rec.name : new_name()); }
        } else idle_lists = 0;
        if (save_wait) save_wait--;
        // the sound
        for (int i = 0; i < APP_N; i += SQ_BLOCK) {
            if (mode == M_MINE) rec_run(); else if (mode) song_run(&s);
            sq_block(&q, x + i); for (int k = 0; k < SQ_BLOCK / SQ_TICK; k++) nz[i / SQ_TICK + k] = rate || job_state ? 15 : q.psgv[k];
        }
        if (demo() && s.done) { mode = M_STOP; stat = named = true; }
        mix_fx(x, rate);
        if (job_state) {                // quiet for the card: down to nothing in 16 lists, then (the picture sent) main.c can start
            const float g = quiet >= 16 ? 0.f : 1.f - (float)quiet / 16.f; for (int i = 0; i < APP_N; i++) x[i] *= g;
            if (++quiet > 40 && sent && job_state == 1) job_state = 2;
        }
        dac_block(&d, x, a);
    } else memset(a, 15, sizeof a);
    // the picture: one thing a list, so none of them costs much
    memmove(sx, sx + APP_N, 2 * APP_N * sizeof *sx); memcpy(sx + 2 * APP_N, x, sizeof x);
    static uint8_t turn, waited; static bool half;
    static float c0 = 99; static int b0 = -2, p0 = -1, tr0, st0 = -2; const int beat = beat_now();
    if (msg_left > 0 && --msg_left == 0) stat = true;
    if (sure_left > 0 && --sure_left == 0) sure = -1;
    if (redraw) { redraw = false; c0 = cut; if (page == PG_SOUNDS) { sound_list(); bottom(); } else if (page == PG_MAIN) { sound_row(); keys = true; } else paged = true; }
    else if (paged) { paged = false; if (page == PG_SONG) song_page(); else if (page == PG_STEPS) steps_page(); }
    else if (keys) { keys = false; if (page == PG_MAIN) pads(); }
    else if (named) { named = false; if (page == PG_MAIN) track_names(); }
    else if (beat != b0 || s.sect != p0 || stat) { stat = false; b0 = beat; if (s.tr != tr0) { tr0 = s.tr; keys = true; } p0 = s.sect; status(); }
    else if (page == PG_STEPS && rec_step() != st0) { st0 = rec_step(); ruler(); }
    else if (fabsf(c0 - cut) > .05f && lists % 4 == 0) { c0 = cut; if (page == PG_MAIN) sound_row(); }
    else if (half) { scope(sx, 3 * APP_N, 1); half = false; }
    else if (sent || ++waited > 24) { waited = 0; turn = (uint8_t)((turn + 1) % 4); if (!(turn & 1) && page == PG_MAIN) for (int t = 0; t < 4; t++) meter(t + 2 * turn); else { scope(sx, 3 * APP_N, 0); half = true; } sent = false; }
    // the free writes: the noise channel's, then the VDP's
    static free_t f[APP_FREE]; static free_t *vw[APP_FREE]; int nv = 0; memset(f, 0, sizeof f);
    // a tone's period again (1: a level, not a note), now and then. Its two bytes go either side of a sample whose first
    // volume is the one before's: the second byte takes that volume's place, so the sound is the same
    int heal = 0;
    if (lists % 8 == 4) for (int i = 4; i < APP_FREE && !heal; i++) if (a[i][0] == a[i - 1][0] && (i - 1) % SQ_TICK != 2) heal = i;
    for (int i = 0; i < APP_FREE; i++) {
        if (i == 2 || (i > 2 && i % SQ_TICK == 2 && nz[i / SQ_TICK] != noise)) { noise = nz[i / SQ_TICK]; f[i].port = 0xFF; f[i].data = 0xF0 | noise; }
        else if (i == 1 && noise == 15 && lists % 16 == 0) { f[i].port = 0xFF; f[i].data = 0xE4; }      // white noise, its fastest: again now and then, while it's silent
        else if (heal && i == heal - 1) { f[i].port = 0xFF; f[i].data = (uint8_t)(0x81 | (lists / 8 % 3) << 5); }
        else vw[nv++] = &f[i];
    }
    static const uint8_t reg[8] = {0x02, 0xC0, 0x06, 0xFF, 0x03, 0x36, 0x07, 0x01};                     // synthkernel.asm's, one a list
    vw[0]->port = vw[1]->port = 0xBF; vw[0]->data = reg[lists & 7]; vw[1]->data = (uint8_t)(0x80 | (lists & 7));
    int k = 2;
    if (names >= 768 && lists % 4 == 0) {                                                               // the name table again, a row a time, and no sprites
        static uint32_t row; const uint32_t v = row < 24 ? 0x1800 + row * 32 : 0x1B00;
        vw[k]->port = vw[k + 1]->port = 0xBF; vw[k]->data = (uint8_t)v; vw[k + 1]->data = (uint8_t)(v >> 8 | 0x40); k += 2;
        for (int i = 0; i < (row < 24 ? 32 : 1); i++, k++) { vw[k]->port = 0xBE; vw[k]->data = row < 24 ? (uint8_t)(row * 32 + i) : 0xD0; }
        row = row < 24 ? row + 1 : 0;
    }
    picture(vw + k, nv - k);
    uint8_t *o = list;
    for (int i = 0; i < APP_N; i++) {
        *o++ = 0x90 | a[i][0]; *o++ = 0xB0 | a[i][1]; *o++ = 0xD0 | a[i][2];
        if (i < APP_FREE) { *o++ = f[i].port; *o++ = f[i].data; }
    }
    if (heal) { uint8_t *w = list + heal * 5; w[0] = 0x00; }
    lists++;
}

// ---- the start --------------------------------------------------------------------------
void app_start(int16_t *samples, uint8_t *mem) {
    if (samples) { song_samples(samples); have_samples = true; }
    for (nbi = 0; nbi < song_nsounds && nbi < 32; nbi++) bi[nbi] = song_sounds[nbi].name;
    rec_init(mem); ring = mem ? (int16_t *)(mem + REC_MEM) : NULL;
    if (ring) memset(ring, 0, RING * sizeof *ring);
    picture_start();
}
void *app_scratch(size_t n) { return n <= sizeof q ? (void *)&q : NULL; }
void app_tune(float per, const float ladder[3][16]) {
    sq_init(&q, 3579545.f / per); q.gain = 1.9f; q.budget = 2.8f;
    dac_init(&d, ladder, per, APP_GAP_T, 1.35f);
    q.patch[T_DRUM] = *song_sounds[song_nsounds - 1].p; q.lev[T_DRUM] = 1.15f;
    s.q = &q; s.done = true; s.steplen = 1;
    sq_tempo(&q, SONG_BPM, .75f, .42f);
    tuned = true; pick_sound(first >= 0 ? first : 0, 0); redraw = true; bottom();
}
#ifdef APP_TEST
#include <stdio.h>
void app_song_say(void) {
    int n = 0; for (int p = 0; p < REC_PATS; p++) for (int t = 0; t < REC_TRACKS; t++) n += rec.n[p][t];
    printf("song: \"%s\" %d notes, tracks", rec.name, n); for (int t = 0; t < REC_TRACKS; t++) printf(" %s", rec.snd[t].kind ? rec.snd[t].name : "-");
    printf(", %s; songs:", rec.changed ? "changed" : "saved"); for (int i = 0; i < nsongs; i++) printf(" %s", songs[i]); printf("\n");
}
void app_banks_say(void) { printf("banks:"); for (int i = 0; i < nbanks; i++) { char a[11], b[11]; sound_name(a, i, 0); sound_name(b, i, sounds(i) - 1); printf("%s%s (%s to %s)", i == bk ? " *" : " ", bank[i].name, a, b); } printf("\n"); }
#endif
