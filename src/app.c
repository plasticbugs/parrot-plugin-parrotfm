// app.c -- the instrument: what is played, the sounds, the picture and the list for the console
#include "app.h"
#include <math.h>
#include <string.h>

#include "dac.h"
#include "font8.h"
#include "logo.h"
#include "song.h"

enum { UP = 1, RIGHT = 2, DOWN = 4, LEFT = 8, FIRE_L = 16, FIRE_R = 32 };      // cvinput.h's
enum { T_LIVE = SQ_LIVE, T_LIVE2, T_DRUM, T_SHOT };
enum { BLACK = 1, GREEN, LGREEN, DBLUE, LBLUE, DRED, CYAN, RED, LRED, DYELLOW, LYELLOW, DGREEN, MAGENTA, GRAY, WHITE };

static sq_t q;
static song_t s;
static dac_t d;
static bool tuned, have_samples;
static float note_late, note_per;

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
static int mode;                        // 0 stopped, 1 the song, 2 the FM one, 3 the Christmas one, 4 the jam
static bool listing;                    // the list of sounds is up

// a pad is the phone's order: 1-9, *, 0, #
static int pad_of(int8_t key) { return key < 0 ? -1 : key == 0 ? 10 : key == 10 ? 9 : key == 11 ? 11 : key - 1; }
static const uint8_t chord[12][4] = {       // the pad sound's: the song's chords, and their neighbours
    {50, 53, 60, 64}, {46, 53, 57, 62}, {43, 53, 57, 58}, {45, 55, 62, 64}, {45, 55, 61, 64}, {53, 57, 60, 67},
    {52, 55, 60, 62}, {48, 55, 62, 64}, {50, 57, 60, 65}, {55, 58, 62, 65}, {57, 60, 64, 67}, {62, 65, 69, 76},
};
static const char *const chord_n[12] = {"DM9", "BB7", "GM9", "A4", "A7", "F9", "C9", "C", "DM7", "GM7", "AM7", "DM"};
static const char *const drum_n[12] = {"KICK", "SNAR", "CLAP", "HAT", "OPEN", "TOM1", "TOM2", "RIM", "CRSH", "HEY", "STAB", "SQWK"};

static int pad_notes(int p, uint8_t n[4]) {
    static const uint8_t scale[5] = {0, 3, 5, 7, 10};                          // D F G A C: in tune with every chord of the song
    const int up = mode ? s.tr : 0;                                            // (the Christmas song is in F, and goes up to G)
    if (cur.kind == SND_CHORDS) { for (int i = 0; i < 4; i++) n[i] = (uint8_t)(chord[p][i] + up); return 4; }
    n[0] = (uint8_t)(cur.kind == SND_NOTES ? cur.base + 12 * (p / 5) + scale[p % 5] + up : cur.base + p);
    return 1;
}

static void drum_on(int p, float vel) {
    if (p < 9) { sq_on(&q, T_DRUM, 36 + p, vel); return; }
    if (!have_samples) return;
    static const uint8_t which[3] = {7, 6, 9}, note[3] = {60, 50, 60};          // "hey", the stab, the parrot
    const song_sound_t *o = &song_sounds[which[p - 9]];
    sq_off(&q, T_SHOT, -1);
    q.patch[T_SHOT] = *o->p; q.lev[T_SHOT] = o->level; q.cutmul[T_SHOT] = 1;
    sq_on(&q, T_SHOT, note[p - 9], vel);
}
static void live_off(void) { for (int i = 0; i < 4; i++) if (pad1n[i]) sq_off(&q, live, pad1n[i]); memset(pad1n, 0, sizeof pad1n); }
static void live_on(int p) {
    if (cur.kind == SND_DRUMS) { drum_on(p, .95f); return; }
    if (q.patch[live].type == SQ_SAMPLE && !have_samples) return;
    uint8_t n[4]; const int k = pad_notes(p, n);
    if (cur.kind == SND_SLICES) sq_off(&q, live, -1);
    for (int i = 0; i < k; i++) { sq_on(&q, live, n[i], .9f); pad1n[i] = n[i]; }
}
#define FM_LOUD .15f                    // what fm_loud_run() would say of a sound at the song's level
static void pick_sound(int b, int n) {
    sq_off(&q, live, -1); memset(pad1n, 0, sizeof pad1n); memset(pend, 0, sizeof pend);
    live = live == T_LIVE ? T_LIVE2 : T_LIVE;
    for (int i = 0; i < SQ_VOICES; i++) if (q.v[i].on && q.v[i].track == live) q.v[i].on = 0;
    bk = b; sound = n; cut = 0; cutv = 1; q.cutmul[live] = 1; q.wheel[live] = 0; levelling = false;
    sound_name(cur.name, b, n);
    if (bank[b].d) {
        fm_patch_t *const f = &fmp[live - T_LIVE]; fm_unpack(f, bank[b].d + n * FM_PACKED);
        const bool low = strstr(cur.name, "BASS") || strstr(cur.name, "FRETLESS"); sq_patch_t *const p = &q.patch[live]; memset(p, 0, sizeof *p);
        p->type = SQ_FM; p->op6 = f; p->level = 1; p->duck = .12f; p->rev = low ? .03f : .24f; p->dly = low ? 0 : .14f;
        int base = 62; if (low) { base = 38; for (int t = f->tr - 24; t <= -12; t += 12) base += 12; }      // (a bass written an octave up isn't played lower still)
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
}
static void step_sound(int by) {        // the next one, on into the next bank
    int b = bk, n = sound + by;
    if (n < 0) { b = (b + nbanks - 1) % nbanks; n = sounds(b) - 1; } else if (n >= sounds(b)) { b = (b + 1) % nbanks; n = 0; }
    pick_sound(b, n);
}

static bool redraw, keys;               // the sound changed, or a key, and the screen hasn't
void app_midi(const uint8_t *m, int n) {
    if (!tuned || n < 1) return;
    const uint8_t st = m[0] & 0xF0, ch = m[0] & 15, a = n > 1 ? m[1] & 127 : 0, b = n > 2 ? m[2] & 127 : 0;
    const float vel = .25f + .75f * (float)b / 127.f;
    if (ch == 9 && (st == 0x90 || st == 0x80)) {                                // channel 10: the drums
        static const int8_t gm[] = {0, 0, 7, 1, 2, 1, 5, 3, 5, 3, 5, 4, 6, 6, 8, 6};    // 35-50
        if (st == 0x90 && b && a >= 35 && a <= 50) drum_on(gm[a - 35], vel);
        else if (st == 0x90 && b && a >= 51 && a <= 59) drum_on(a & 1 ? 8 : 4, vel);
        return;
    }
    if (st == 0x90 && b) {
        if (cur.kind == SND_DRUMS) { drum_on(a % 12, vel); return; }
        if (q.patch[live].type == SQ_SAMPLE && !have_samples) return;
        pend[a] = 0; sq_on(&q, live, a, bank[bk].d ? (float)b / 127.f : vel);
    } else if (st == 0x80 || st == 0x90) {
        if (sustain) pend[a] = 1; else sq_off(&q, live, a);
    } else if (st == 0xE0) bend = ((float)(a | b << 7) - 8192.f) / 4096.f;
    else if (st == 0xC0) { if (a < sounds(bk)) { pick_sound(bk, a); redraw = true; } }
    else if (st == 0xB0) switch (a) {
        case 0: if (b < nbanks && b != bk) { pick_sound(b, 0); redraw = true; } break;                  // the bank, then the sound
        case 1: if (bank[bk].d) { wheel = (float)b / 127.f; break; }                                    // vibrato; the filter for the others
            cut = ((float)b - 64.f) / 64.f * 3.f; break;
        case 74: cut = ((float)b - 64.f) / 64.f * 3.f; break;
        case 64: sustain = b >= 64; if (!sustain) for (int i = 0; i < 128; i++) if (pend[i]) { pend[i] = 0; sq_off(&q, live, i); } break;
        case 120: case 123: sq_off(&q, live, -1); break;
        default: break;
    }
}

// ---- the whole mix: a filter, and the last bit over and over ----------------------
#define RING 8192
static int16_t ring[RING];
static uint32_t ringp, rlen, rpos, rat, rcount;
static bool rep;
static float f1, f2;
static void mix_fx(float *x, int rate) {                                        // rate: 0 no repeat, else a fraction of a beat
    if (rate && !rep && s.steplen > 0) {
        rep = true; rcount = 0; rpos = 0;
        const float beat = 60.f / (mode ? s.bpm : SONG_BPM) * q.sr;
        rlen = (uint32_t)(beat / (float)rate); if (rlen > RING - 600) rlen = RING - 600;
        rat = (ringp - rlen) & (RING - 1);
    } else if (!rate) rep = false;
    for (int i = 0; i < APP_N; i++) {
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
static void scope(const float *x, int n, int half) {                            // n: 256 and some, to find a place to start; a half of it at a time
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
static void meter(int t) {
    const int col = t < 4 ? 7 : 23, row = METER_ROW + (t & 3); float l = q.peak[t] > .004f ? 1.f + log10f(q.peak[t]) * .55f : 0;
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
static void status(void) {
    static const char *const m[5] = {"STOPPED", "SONG 1", "SONG 2", "XMAS", "JAM"};
    field(16, 1, 7, mode ? LGREEN : LRED, BLACK, m[mode]);
    field(16, 2, 7, WHITE, BLACK, mode == 4 ? "PLAY ON" : mode ? song_part(&s) : "");
    const int b = mode ? song_beat(&s) : -1;
    for (int i = 0; i < 4; i++) put(24 + i * 2, 1, i == b ? (i ? LYELLOW : LRED) : DBLUE, BLACK, "O");
    char t[12]; num(t, (uint32_t)(mode ? s.bpm : SONG_BPM)); strcat(t, " BPM"); field(24, 2, 7, GRAY, BLACK, t);
}
static void bottom(void) {
    if (listing) {
        field(0, 21, 11, GRAY, BLACK, " STICK"); field(11, 21, 21, WHITE, BLACK, "CHOOSE"); put(18, 21, GRAY, BLACK, "KEYPAD"); put(25, 21, WHITE, BLACK, "PLAY");
        field(0, 22, 11, GRAY, BLACK, " LEFT FIRE"); field(11, 22, 21, WHITE, BLACK, "BACK"); if (bank[bk].d) { put(18, 22, GRAY, BLACK, "RIGHT"); put(24, 22, WHITE, BLACK, chords ? "NOTES" : "CHORDS"); }
    } else {
        field(0, 21, 32, WHITE, BLACK, "                     SOUND LIST"); put(11, 21, GRAY, BLACK, "HOLD LEFT");
        field(0, 22, 32, GRAY, BLACK, "LEFT FIRE      HOLD RIGHT"); put(10, 22, WHITE, BLACK, "PLAY"); put(26, 22, WHITE, BLACK, "REPEAT");
    }
    char t[33] = "LATE ", b[12]; num(t + 5, (uint32_t)note_late);
    field(0, 23, 11, note_late > 0 ? LRED : DBLUE, BLACK, t);
    if (note_per > 0) { num(b, (uint32_t)lrintf(note_per * 100.f)); const int n = (int)strlen(b); char o[24]; memcpy(o, b, (size_t)n - 2); o[n - 2] = '.'; memcpy(o + n - 1, b + n - 2, 2); strcpy(o + n + 1, " T"); num(b, (uint32_t)lrintf(3579545.f / note_per)); field(11, 23, 9, DBLUE, BLACK, o); strcat(b, " HZ"); field(22, 23, 10, DBLUE, BLACK, b); }
    if (!have_samples) field(0, 23, 32, LRED, BLACK, "NO PSRAM: THE SAMPLES ARE OFF");
}
void app_note(int which, float v) { float *p = which ? &note_per : &note_late; if (*p != v) { *p = v; bottom(); } }

static void middle(void) {                                                      // under the wave: the meters, the sound and the keypads, or the list
    memset(want + METER_ROW * 256, 0, 13 * 256); memset(want + TABLE + METER_ROW * 256, WHITE << 4 | BLACK, 13 * 256);
    if (listing) { sound_list(); bottom(); return; }
    static const uint8_t mc[8] = {LRED, LYELLOW, LGREEN, CYAN, LRED, LYELLOW, LGREEN, CYAN};
    for (int t = 0; t < 8; t++) { put(t < 4 ? 1 : 17, METER_ROW + (t & 3), GRAY, BLACK, track_n[t]); memset(want + TABLE + ((METER_ROW + (t & 3)) * 32 + (t < 4 ? 7 : 23)) * 8, mc[t] << 4 | DBLUE, 64); for (int c = 0; c < 8; c++) { uint8_t *k = want + TABLE + ((METER_ROW + (t & 3)) * 32 + (t < 4 ? 7 : 23) + c) * 8; k[0] = k[7] = k[6] = BLACK << 4 | BLACK; } }
    put(1, 16, LBLUE, BLACK, "CONTROLLER 1"); put(17, 16, LRED, BLACK, "CONTROLLER 2");
    sound_row(); pads(); bottom();
}
static void picture_start(void) {
    memset(want + TABLE, WHITE << 4 | BLACK, TABLE);
    for (int i = 0; i < 2 * TABLE; i++) shown[i] = (uint8_t)~want[i];
    title();
    static const uint8_t sc[SCOPE_ROWS] = {LRED, LYELLOW, LGREEN, LYELLOW, LRED};
    for (int r = 0; r < SCOPE_ROWS; r++) memset(want + TABLE + (SCOPE_ROW + r) * 256, sc[r] << 4 | BLACK, 256);
    sound_name(cur.name, 0, 0); cur.base = song_sounds[0].base; middle(); status();
}

// ---- controller 1's stick and left fire ---------------------------------------------------
#define AFTER 54                        // lists: a third of a second
static bool again;                      // a key is down and the sound changed: play it again, once its level is known
static void choose(int b, int n) { pick_sound(b, n); again = pad1 >= 0; redraw = true; }
static void controls(uint8_t held) {
    static uint8_t was; static int fl, rep; const uint8_t down = held & (uint8_t)~was; was = held;
    // left fire: let go of soon, the music; held, the list. In the list it's the way back
    if (down & FIRE_L) { if (listing) { listing = false; middle(); fl = 0; } else fl = 1; }
    else if (fl && held & FIRE_L) { if (++fl > AFTER) { fl = 0; listing = true; middle(); } }
    else if (fl) { fl = 0; static const uint8_t w[5] = {0, SONG_SONG, SONG_FM, SONG_XMAS, SONG_JAM}; mode = (mode + 1) % 5; if (mode) song_start(&s, &q, w[mode]); else song_stop(&s); status(); }
    // the stick: once, then over and over while it's held
    const uint8_t st = held & 15; uint8_t go = down & 15; if (!st || go) rep = 0; else if (++rep >= AFTER) { go = st; rep -= 16; }
    if (listing) {
        int b = bk, n = sound; const int k = sounds(bk);
        if (go & (UP | DOWN)) { const int c = n / 11 * 11, rows = k - c < 11 ? k - c : 11; n = c + (n - c + (go & UP ? rows - 1 : 1)) % rows; }
        else if (go & LEFT) { if (n >= 11) n -= 11; else { b = (b + nbanks - 1) % nbanks; const int m = sounds(b); n += (m - 1) / 11 * 11; if (n >= m) n = m - 1; } }
        else if (go & RIGHT) { if (n / 11 < (k - 1) / 11) { n += 11; if (n >= k) n = k - 1; } else { b = (b + 1) % nbanks; n %= 11; } }
        if (b != bk || n != sound) choose(b, n);
        if (down & FIRE_R && bank[bk].d) { chords = !chords; choose(bk, sound); }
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
static int picture(free_t *const *w, int n) {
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

void app_list(const app_in_t *in, uint8_t list[APP_LIST]) {
    static float sx[APP_N * 3];
    static float x[APP_N]; static uint8_t a[APP_N][3]; uint8_t nz[APP_N / SQ_TICK];          // (static: the stack is 4K)
    memset(x, 0, sizeof x);
    memset(nz, 15, sizeof nz);
    if (tuned) {
        // what is played
        controls(in->held1);
        const int p1 = pad_of(in->key1), p2 = pad_of(in->key2);
        if (p1 != pad1) { live_off(); pad1 = (int8_t)p1; again = false; if (p1 >= 0) live_on(p1); keys = true; }
        if (p2 != pad2) { pad2 = (int8_t)p2; if (p2 >= 0) drum_on(p2, .95f); keys = true; }
        level_run(); if (again && !levelling) { again = false; if (pad1 >= 0) live_on(pad1); }
        cutv += (exp2f(bank[bk].d ? cut * .5f : cut) - cutv) * .2f; q.cutmul[live] = cutv; q.bend[live] = bend; q.wheel[live] = wheel;
        dj = in->held2 & UP ? 1.f : in->held2 & DOWN ? -1.f : in->dj;
        dj *= .93f; q.throw_ = in->held2 & (LEFT | RIGHT) ? 1.f : 0.f;
        const int rate = in->held1 & FIRE_R && !listing ? 2 : in->held2 & FIRE_L ? 4 : in->held2 & FIRE_R ? 8 : 0;
        // the sound
        for (int i = 0; i < APP_N; i += SQ_BLOCK) { if (mode) song_run(&s); sq_block(&q, x + i); for (int k = 0; k < SQ_BLOCK / SQ_TICK; k++) nz[i / SQ_TICK + k] = rate ? 15 : q.psgv[k]; }
        if (mode && s.done) { mode = 0; status(); }
        mix_fx(x, rate);
        dac_block(&d, x, a);
    } else memset(a, 15, sizeof a);
    // the picture: one thing a list, so none of them costs much
    memmove(sx, sx + APP_N, 2 * APP_N * sizeof *sx); memcpy(sx + 2 * APP_N, x, sizeof x);
    static uint8_t turn, waited; static bool half;
    static float c0 = 99; static int b0 = -2, p0 = -1, tr0; const int beat = mode ? song_beat(&s) : -1;
    if (redraw) { redraw = false; c0 = cut; if (listing) { sound_list(); bottom(); } else { sound_row(); keys = true; } }
    else if (keys) { keys = false; if (!listing) pads(); }
    else if (beat != b0 || s.sect != p0) { b0 = beat; if (s.tr != tr0) { tr0 = s.tr; keys = true; } p0 = s.sect; status(); }
    else if (fabsf(c0 - cut) > .05f && lists % 4 == 0) { c0 = cut; if (!listing) sound_row(); }
    else if (half) { scope(sx, 3 * APP_N, 1); half = false; }
    else if (sent || ++waited > 24) { waited = 0; turn = (uint8_t)((turn + 1) % 4); if (!(turn & 1) && !listing) for (int t = 0; t < 4; t++) meter(t + 2 * turn); else { scope(sx, 3 * APP_N, 0); half = true; } sent = false; }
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
void app_start(int16_t *samples) {
    if (samples) { song_samples(samples); have_samples = true; }
    picture_start();
}
void *app_scratch(size_t n) { return n <= sizeof q ? (void *)&q : NULL; }
void app_tune(float per, const float ladder[3][16]) {
    sq_init(&q, 3579545.f / per); q.gain = 1.9f; q.budget = 2.8f;
    dac_init(&d, ladder, per, APP_GAP_T, 1.35f);
    q.patch[T_DRUM] = *song_sounds[song_nsounds - 1].p; q.lev[T_DRUM] = 1.15f;
    s.q = &q; s.done = true; s.steplen = 1;
    note_per = per; sq_tempo(&q, SONG_BPM, .75f, .42f);
    tuned = true; pick_sound(first >= 0 ? first : 0, 0); redraw = true; bottom();
}
#ifdef APP_TEST
#include <stdio.h>
void app_banks_say(void) { printf("banks:"); for (int i = 0; i < nbanks; i++) { char a[11], b[11]; sound_name(a, i, 0); sound_name(b, i, sounds(i) - 1); printf("%s%s (%s to %s)", i == bk ? " *" : " ", bank[i].name, a, b); } printf("\n"); }
#endif
