#include "song.h"
#include <string.h>
#include <math.h>
#include "samples.h"
#include "fmbanks.h"
#define SWING .10f
enum { DRM, BAS, PAD, ARP, LEA, VOX, BRK, STB };
// ---- sounds ---------------------------------------------------------------
static const sq_drum_t kit[] = {
//   f0   sweep sdec  f1  mix1 tdec tlev   nf    nq  hp ndec nlev bst drive psg  pdec choke
    {50,  5.2f, .022f, 0, 0,   .17f, 1.05f, 2600, .7f, 0, .003f, .30f, 0, 1.5f, 0, .1f, 0},      // k kick
    {182, .5f,  .02f, 330, .4f, .07f, .60f, 1900, .6f, 1, .085f, .55f, 0, 1.4f, .34f, .055f, 0}, // s snare
    {0,   0,    .1f,  0, 0,   .1f,  0,     1250, 1.6f, 0, .090f, 1.3f, 3, 1.3f, .30f, .05f, 0},  // c clap
    {0,   0,    .1f,  0, 0,   .1f,  0,     6200, .8f, 1, .020f, .16f, 0, 1.0f, .34f, .016f, 1},  // h hat
    {0,   0,    .1f,  0, 0,   .1f,  0,     6000, .8f, 1, .110f, .16f, 0, 1.0f, .36f, .085f, 1},  // o open hat
    {92,  .9f,  .05f, 0, 0,   .16f, .9f,   900, .7f, 0, .01f, .1f, 0, 1.3f, 0, .1f, 0},          // l low tom
    {148, .9f,  .05f, 0, 0,   .13f, .85f,  900, .7f, 0, .01f, .1f, 0, 1.3f, 0, .1f, 0},          // m high tom
    {810, .1f,  .01f, 1260, .5f, .014f, .9f, 2000, .7f, 0, .004f, .2f, 0, 1.2f, 0, .1f, 0},      // r rim
    {0,   0,    .1f,  0, 0,   .1f,  0,     5200, .6f, 1, .700f, .26f, 0, 1.0f, .30f, .32f, 0},   // x crash
};
#define DRUMS {.type = SQ_DRUMS, .kit = kit, .kitn = 9, .level = .60f, .rev = .05f}
static const sq_patch_t p_drums = DRUMS;
static const sq_patch_t p_bass = {.w1 = SQ_SAW, .w2 = SQ_PULSE, .mono = 1, .mix = .35f, .cent2 = 7, .pw = .42f, .sub = .55f, .cut = 135, .res = .52f, .track = .35f, .envf = 3.3f, .drive = 1.15f,
    .amp = {.002f, .4f, .75f, .07f}, .flt = {.001f, .19f, .12f, .12f}, .glide = .055f, .level = 0.62f, .duck = .30f};
static const sq_patch_t p_pad = {.w1 = SQ_SAW, .w2 = SQ_SAW, .filter = SQ_LP4, .fx_chorus = 1, .mix = .45f, .cent2 = 9, .uni = 8, .pw = .5f, .cut = 620, .res = .16f, .track = .3f, .envf = 1.2f, .drive = .7f,
    .amp = {.35f, .8f, .85f, .7f}, .flt = {.7f, 1.2f, .5f, .8f}, .lfo = .23f, .lfo_cut = .25f, .level = 0.3f, .rev = .45f, .duck = .55f};
static const sq_patch_t p_arp = {.w1 = SQ_PULSE, .w2 = SQ_SAW, .filter = SQ_LP4, .mix = .35f, .semi2 = 12, .cent2 = -5, .pw = .33f, .cut = 420, .res = .38f, .track = .5f, .envf = 2.9f, .drive = .9f,
    .amp = {.001f, .22f, .0f, .12f}, .flt = {.001f, .13f, .0f, .1f}, .level = 0.5f, .dly = .42f, .rev = .18f, .duck = .25f};
static const sq_patch_t p_lead = {.w1 = SQ_SAW, .w2 = SQ_PULSE, .mono = 1, .mix = .42f, .cent2 = 11, .uni = 9, .pw = .36f, .pwm = .1f, .cut = 1500, .res = .30f, .track = .5f, .envf = 1.5f, .drive = .85f,
    .amp = {.008f, .5f, .8f, .16f}, .flt = {.01f, .4f, .4f, .2f}, .lfo = 5.3f, .lfo_pitch = .22f, .lfo_delay = .45f, .glide = .05f, .level = 0.56f, .dly = .34f, .rev = .22f, .duck = .12f};
static const sq_patch_t p_keys = {.w1 = SQ_SINE, .w2 = SQ_SINE, .filter = SQ_LP2, .fx_chorus = 1, .fm = .36f, .semi2 = 12, .cent2 = 2, .cut = 5200, .res = .05f, .track = .3f, .drive = .8f,
    .amp = {.002f, 1.5f, .18f, .35f}, .flt = {.001f, .5f, .22f, .3f}, .level = 0.23f, .rev = .25f, .duck = .25f};
static const sq_patch_t p_choir = {.type = SQ_SAMPLE, .smp = &s_choir, .filter = SQ_LP2, .cut = 4500, .res = .1f, .drive = .9f, .amp = {.03f, .5f, .9f, .5f}, .flt = {.01f, .5f, 1, .5f}, .lfo = 4.8f, .lfo_pitch = .08f, .level = 0.75f, .dly = .2f, .rev = .5f, .duck = .3f};
static const sq_patch_t p_hey = {.type = SQ_SAMPLE, .smp = &s_hey, .filter = SQ_LP2, .cut = 7000, .res = 0, .drive = .9f, .amp = {.001f, .5f, 1, .08f}, .flt = {.01f, .5f, 1, .5f}, .level = 1.1f, .dly = .35f, .rev = .25f};
static const sq_patch_t p_break = {.type = SQ_SAMPLE, .smp = &s_break, .filter = SQ_LP4, .cut = 8000, .res = .12f, .drive = 1.0f, .amp = {.001f, .5f, 1, .012f}, .flt = {.01f, .5f, 1, .5f}, .level = 0.78f, .rev = .06f};
static const sq_patch_t p_stab = {.type = SQ_SAMPLE, .smp = &s_stab, .filter = SQ_LP4, .cut = 2600, .res = .25f, .envf = 1.0f, .drive = 1.1f, .amp = {.001f, .6f, .6f, .15f}, .flt = {.001f, .3f, .2f, .2f}, .level = 1.15f, .dly = .40f, .rev = .25f, .duck = .25f};
static const sq_patch_t p_parrot = {.type = SQ_SAMPLE, .smp = &s_parrot, .filter = SQ_LP2, .cut = 8000, .drive = .9f, .amp = {.001f, .5f, 1, .1f}, .flt = {.01f, .5f, 1, .5f}, .level = 1.1f, .dly = .45f, .rev = .3f};
// ---- patterns: a token a 16th. Notes, or k s c h o l m r x for drums, joined by commas;
// - holds, . rests, ~ slides in, ! louder, ? softer
static const char *const d_a = "k!,h . h? . s!,h . h? k k?,h k h . s!,h . o? ."
    " k!,h . h? . s!,h . h? k h k h? . s!,h s? k,o? .";
static const char *const d_b = "k!,h . h h? s!,c,h . h k h k h h? s!,c,h . h,o? k?"
    " k!,h . h h? s!,c,h . h k h k h k? s!,c,h s? k,o? s?";
static const char *const d_fill = "k!,h . h? . s!,h . h? k m! m l! . s! s s! s!";
static const char *const d_half = "k! . . . . . . . r . . r . . . ." " . . k . . . . . r? . r . . . . .";
static const char *const d_hit = "k!,x! . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ";
static const char *const b_a =
    "D2! . D2 D3 . D2 . F2 . ~G2 . D2? C3 . A2 C2 "
    "Bb1! . Bb1 Bb2 . Bb1 . D2 . ~F2 . Bb1? A2 . F2 A1 "
    "G1! . G1 G2 . G1 . Bb1 . ~D2 . G1? F2 . D2 F1 "
    "A1! . A1 A2 . A1 . C#2 . ~E2 . A1? G2 . E2 ~C#2 ";
static const char *const b_b =
    "F2! - . F2 . . F3 . F2 . . C2 . E2 ~F2 . "
    "E2! - . E2 . . E3 . C2 . . G2 . C2 ~D2 . "
    "D2! - . D2 . . D3 . D2 . . A2 . C3 ~D3 . "
    "Bb1! - . Bb1 . . Bb2 . Bb1 . D2 . F2 . ~C2 . ";
static const char *const c_a = "D3,F3,C4,E4 - - - - - - - - - - - - - - - Bb2,F3,A3,D4 - - - - - - - - - - - - - - - "
    "G2,F3,A3,Bb3 - - - - - - - - - - - - - - - A2,G3,D4,E4 - - - - - - - A2,G3,C#4,E4 - - - - - - - ";
static const char *const c_b = "F3,A3,C4,G4 - - - - - - - - - - - - - - - E3,G3,C4,D4 - - - - - - - - - - - - - - - "
    "D3,F3,C4,E4 - - - - - - - - - - - - - - - Bb2,F3,A3,C4 - - - - - - - - - - - - - - - ";
static const char *const a_a =
    "D4! A4 F4 C5! A4 F4 E5! C5 D4 A4! F4 C5 A4! E4 C5 F4 " "D4! A4 F4 Bb4! A4 F4 D5! Bb4 D4 A4! F4 Bb4 A4! D4 C5 F4 "
    "D4! Bb4 G4 A4! Bb4 G4 D5! A4 D4 Bb4! F4 A4 G4! D4 Bb4 F4 " "E4! A4 G4 D5! A4 G4 E5! D5 C#4 A4! E4 G4 C#5! E4 A4 G4 ";
static const char *const l_b =
    "C5! - - - A4 - G4 - A4 - - - - . F4 G4 " "G4! - - - E4 - D4 - E4 - ~G4 - - - - . "
    "F4! - - A4 - - D5 - - - C5 - A4 - G4 - " "A4! - - - - - - - G4 - F4 - ~E4 - F4 - "
    "C5! - - - D5 - C5 - A4 - - - - . A4 C5 " "D5! - - - C5 - G4 - E4 - - - - - . . "
    "F5! - - E5 - - D5 - - - C5 - D5 - A4 - " "C5! - - - Bb4 - A4 - G4 - ~A4 - - - - - ";
static const char *const v_brk = "D4 - - - - - - - - - - - . . . . F4 - - - - - - - - - ~D4 - - - . . " "Bb3 - - - - - - - - - - - . . . . C#4 - - - - - - - E4 - - - - - - - ";
static const char *const v_c = "F4 - - - - - - - - - - - - - - - G4 - - - - - - - - - - - - - - - " "A4 - - - - - - - - - - - - - - - F4 - - - - - - - - - - - - - - - ";
static const char *const h_brk = ". . . . . . . . . . C4 . . . . . . . . . . . . . . . C4 . . . Eb4? . " ". . . . . . . . . . C4 . . . . . C4 . . C4 . . C4 . C4 . C4 . D4 D4 E4 F4 ";
// slices of the break, played as they were, then cut up (C2 is slice 0)
static const char *const k_fwd = "C2 C#2 D2 D#2 E2 F2 F#2 G2 G#2 A2 A#2 B2 C3 C#3 D3 D#3 " "C2 C#2 D2 C2 E2 F2 A#2 G2 A#2 A2 E2 B2 C3 D3 C3 C3 ";
static const char *const k_cut = "C2 C2 D2 G2 E2 F2 F#2 A#2 C2 A2 A#2 E2 C3 C#3 D3 D#3 " "C2 C#2 C2 C2 E2 E2 F#2 G2 G#2 A#2 A#2 B2 E2 E2 C3 C3 ";
static const char *const s_c = ". . . F3 . . F3 . . . . . . . . . . . . E3 . . E3 . . . . . . G3 . . " ". . . D3 . . D3 . . . . . . . . . . . . Bb2 . . Bb2 . . . C3 . . . . . ";
static const char *const e_a = "D4,F4,C5,E5 - - - . . D4,F4,C5 - . . . . E5? - D5? - " "Bb3,F4,A4,D5 - - - . . Bb3,F4,A4 - . . . . C5? - A4? - "
    "G3,F4,A4,Bb4 - - - . . G3,F4,Bb4 - . . . . D5? - Bb4? - " "A3,G4,D5,E5 - - - . . A3,G4,D5 - . . A3,G4,C#5,E5 - - - - - ";
static const char *const end_c = "D3,F3,C4,E4,A4 - - - - - - - - - - - - - - - - - - - - - - - . . . . . . . . . . . . . . . . . . . . . . . . ";
static const char *const end_b = "D2! - - - - - - - - - - - - - - - - - - - . . . . . . . . . . . . . . . . . . . . . . . . . . . . ";
typedef struct { uint8_t t; const sq_patch_t *p; const char *s; float cut0, cut1, lev0, lev1; } part_t;
typedef struct { uint8_t bars; float crush0, crush1; part_t part[9]; } sect_t;
#define END {0xFF, 0, 0, 0, 0, 0, 0}
static const sect_t song[] = {
    {4, 0, 0, {{PAD, &p_pad, c_a, .35f, 1.3f, .7f, 1}, {ARP, &p_arp, a_a, .45f, 1.1f, .0f, .9f}, {STB, &p_parrot, "C4", 1, 1, .4f, .4f}, END}},
    {3, 0, 0, {{DRM, &p_drums, d_a, 1, 1, 1, 1}, {BAS, &p_bass, b_a, .8f, 1.1f, 1, 1}, {PAD, &p_pad, c_a, 1, 1, .75f, .75f}, {ARP, &p_arp, a_a, 1, 1.2f, .7f, .7f}, {STB, &p_keys, e_a, 1, 1, 1, 1}, END}},
    {1, 0, 0, {{DRM, &p_drums, d_fill, 1, 1, 1, 1}, {BAS, &p_bass, "A1! . A1 A2 . A1 . C#2 . ~E2 . A1? G2 . E2 ~C#2", 1.1f, 1.8f, 1, 1}, {PAD, &p_pad, "A2,G3,D4,E4 - - - - - - - A2,G3,C#4,E4 - - - - - - -", 1, 1.6f, .75f, .75f}, {ARP, &p_arp, "E4! A4 G4 D5! A4 G4 E5! D5 C#4 A4! E4 G4 C#5! E4 A4 G4", 1.2f, 2.0f, .7f, .8f}, {STB, &p_keys, "A3,G4,D5,E5 - - - . . A3,G4,D5 - . . A3,G4,C#5,E5 - - - - -", 1, 1, 1, 1}, END}},
    {8, 0, 0, {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &p_bass, b_b, 1.1f, 1.3f, 1, 1}, {PAD, &p_pad, c_b, 1.1f, 1.4f, .85f, .85f}, {LEA, &p_lead, l_b, .85f, 1.25f, 1, 1}, END}},
    {4, .55f, 0, {{DRM, &p_drums, d_half, 1, 1, .8f, .8f}, {VOX, &p_choir, v_brk, 1, 1, 1, 1}, {BRK, &p_break, k_fwd, .10f, 1.0f, .8f, .9f}, {STB, &p_hey, h_brk, 1, 1, .8f, .9f}, {PAD, &p_pad, c_a, .5f, 2.2f, .5f, .9f}, END}},
    {8, 0, 0, {{DRM, &p_drums, d_b, 1, 1, .95f, .95f}, {BAS, &p_bass, b_b, 1.4f, 2.0f, 1, 1}, {BRK, &p_break, k_cut, 1, 1, .55f, .55f}, {LEA, &p_lead, l_b, 1.3f, 1.7f, 1, 1}, {VOX, &p_choir, v_c, 1, 1, .7f, .7f}, {STB, &p_stab, s_c, 1, 1.5f, .9f, .9f}, {PAD, &p_pad, c_b, 1.2f, 1.2f, .5f, .5f}, END}},
    {3, 0, 0, {{DRM, &p_drums, d_hit, 1, 1, 1, 1}, {BAS, &p_bass, end_b, 1.4f, .5f, 1, 1}, {PAD, &p_pad, end_c, 1.6f, .3f, 1, 1}, {STB, &p_parrot, ". . . . . . . . . . . . . . . . . . . . . . . . C4", 1, 1, .6f, .6f}, END}},
};
// ---- the FM song: every sound but the drums has six operators -------------------
enum { F_TINE, F_SLAP, F_STR, F_MAR, F_FLUTE, F_HARM, F_BRASS, F_CHOIR, F_BELL, F_KAL, F_GLASS, F_SAX, F_N };
static fm_patch_t fs[F_N];
static const char *const fs_n[F_N] = {"TINE PIANO", "SLAP BASS", "STRINGS", "MARIMBA", "FLUTE", "HARMONICA", "BRASS HIT", "CHOIR AH", "TUBE BELL", "KALIMBA", "GLASS PAD", "SAX"};
#define FM6(n, ...) {.type = SQ_FM, .op6 = &fs[n], __VA_ARGS__}
static const sq_patch_t f_tine = FM6(F_TINE, .level = .21f, .fx_chorus = 1, .rev = .22f, .dly = .08f, .duck = .20f), f_slap = FM6(F_SLAP, .mono = 1, .level = .28f, .duck = .25f),
    f_str = FM6(F_STR, .level = .25f, .rev = .40f, .duck = .30f), f_mar = FM6(F_MAR, .level = .42f, .rev = .25f, .dly = .30f, .duck = .1f), f_flute = FM6(F_FLUTE, .mono = 1, .level = .55f, .rev = .35f, .dly = .28f),
    f_harm = FM6(F_HARM, .mono = 1, .level = .36f, .rev = .30f, .dly = .30f), f_brass = FM6(F_BRASS, .level = .32f, .rev = .30f, .dly = .15f), f_choir = FM6(F_CHOIR, .level = .31f, .rev = .50f),
    f_bell = FM6(F_BELL, .level = .28f, .rev = .45f, .dly = .35f), f_kal = FM6(F_KAL, .level = .50f, .rev = .30f, .dly = .40f), f_glass = FM6(F_GLASS, .level = .30f, .rev = .50f, .duck = .3f), f_sax = FM6(F_SAX, .mono = 1, .level = .30f, .rev = .30f, .dly = .30f);
#define BAR " - - - - - - - - - - - - - - - "
#define HALF " - - - - - - - "
static const char *const ft_i = "C4,E4,F4,A4" BAR "Bb3,D4,F4,A4" BAR "A3,C4,D4,F4" BAR "G3,D4,E4,A4" HALF "G3,C#4,E4,A4" HALF;
static const char *const ft_v =
    "C4,E4,F4,A4! - - - . . C4,E4,F4,A4? - . . C4,E4,F4,A4 - - - . . " "Bb3,D4,F4,A4! - - - . . Bb3,D4,F4,A4? - . . Bb3,D4,F4,A4 - - - . . "
    "A3,C4,D4,F4! - - - . . A3,C4,D4,F4? - . . A3,C4,D4,F4 - - - . . " "G3,D4,E4,A4! - - - . . G3,D4,E4,A4? - . . G3,C#4,E4,A4 - - - . . ";
static const char *const ft_c =
    "D4,F4,A4,C5! - - . . . D4,F4,A4,C5? - - . . D4,F4,A4,C5 - - . . " "C#4,E4,G4,Bb4! - - . . . C#4,E4,G4,Bb4? - - . . C#4,E4,G4,Bb4 - - . . "
    "C4,E4,F4,A4! - - . . . C4,E4,F4,A4? - - . . C4,E4,F4,A4 - - . . " "Bb3,D4,Eb4,G4! - - . . . Bb3,D4,Eb4,G4? - A3,D4,Eb4,G4! - - - . . . . ";
static const char *const fb_v = "D3! . . D3? . D4 . . D3! . A3? . C4 . A3 . " "G2! . . G2? . G3 . . G2! . D3? . F3 . D3 . " "Bb2! . . Bb2? . Bb3 . . Bb2! . F3? . A3 . F3 . " "A2! . . A2? . A3 . . A2! . E3? . G3 . C#3 . ";
static const char *const fb_c = "Bb2! - . Bb3 . Bb2? Bb3 . Bb2! - . F3 . A3 Bb3 . " "A2! - . A3 . A2? A3 . A2! - . E3 . G3 A3 . " "D3! - . D4 . D3? D4 . D3! - . A3 . C4 D4 . " "C3! - . C4 . C3? C4 . F2! - . F3 . A3 C4 . ";
static const char *const fs_c = "A3,D4,F4" BAR "G3,C#4,E4" BAR "F3,C4,E4" BAR "G3,Bb3,Eb4" HALF "A3,C4,Eb4" HALF;
static const char *const fm_v = "D5! . A4 . F5 . A4 C5! . E5 . A4 . D5 . A4? " "D5! . Bb4 . F5 . Bb4 A4! . D5 . Bb4 . G5 . D5? " "D5! . Bb4 . F5 . A4 C5! . D5 . A4 . F5 . C5? " "E5! . A4 . G5 . A4 D5! . E5 . C#5 . G5 . E5? ";
static const char *const ff_v = "A5 - - - - - G5 - F5 - - - E5 - D5 - " "D5 - - - - - - - . . F5 - A5 - G5 - " "F5 - - - D5 - - - C5 - D5 - F5 - A5 - " "G5 - - - - - E5 - C#5 - - - - - . . ";
static const char *const fl_c =
    "A4 - C5 - D5 - - - . . C5 - A4 - G4 - " "G4 - - E4 - - C#4 - E4 - G4 - Bb4 - A4 - " "A4 - - - - - F4 - G4 - A4 - - - . . " "Bb4 - - A4 - - G4 - A4 - F4 - Eb4 - C4 - "
    "D4 - F4 - A4 - - - . . C5 - D5 - F5 - " "E5 - - C#5 - - A4 - G4 - Bb4 - C#5 - E5 - " "F5 - - - E5 - D5 - C5 - A4 - - - - - " "G4 - Bb4 - D5 - - - C5 - A4 - - - . . ";
static const char *const fh_c = ". . . . . . . . . . . . . . . . " ". . . . . . . . . . . . . . E4,G4,C#5! - " ". - . . . . . . . . . . . . . . " ". . . . . . . . . . . . D4,G4,Bb4! . Eb4,G4,A4! . ";
static const char *const fc_k = "D4,F4,A4,C5" BAR "Bb3,D4,F4,A4" BAR "G3,Bb3,D4,F4" BAR "A3,C#4,E4,G4" BAR;
static const char *const fe_k = "D5 - - - - - - - A5 - - - - - - - " "F5 - - - - - - - D5 - - - - - - - " "Bb4 - - - - - - - G5 - - - - - - - " "A5 - - - - - - - C#5 - - - - - - - ";
static const char *const fe_e = "D4,A4,C5,F5" BAR ". . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ", *const fb_e = "D3! - - - - - - - - - - - . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ";
static const sect_t fmsong[] = {
    {4, 0, 0, {{STB, &f_tine, ft_i, .8f, 1.1f, 1, 1}, {PAD, &f_glass, fc_k, .7f, 1.2f, .4f, 1}, {ARP, &f_kal, fm_v, 1, 1, 0, 1}, {VOX, &f_bell, "D5 - - - - - - - - - - - - - - - . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .", 1, 1, 1, 1}, END}},
    {4, 0, 0, {{DRM, &p_drums, d_a, 1, 1, .9f, .9f}, {BAS, &f_slap, fb_v, 1, 1.2f, 1, 1}, {STB, &f_tine, ft_v, 1, 1.3f, 1, 1}, {ARP, &f_mar, fm_v, 1, 1, .8f, .8f}, END}},
    {4, 0, 0, {{DRM, &p_drums, d_a, 1, 1, .95f, .95f}, {BAS, &f_slap, fb_v, 1.1f, 1.4f, 1, 1}, {STB, &f_tine, ft_v, 1.1f, 1.4f, .9f, .9f}, {ARP, &f_mar, fm_v, 1, 1, .6f, .6f}, {LEA, &f_flute, ff_v, 1, 1, 1, 1}, END}},
    {8, 0, 0, {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &f_slap, fb_c, 1.2f, 1.5f, 1, 1}, {STB, &f_tine, ft_c, 1.2f, 1.4f, .9f, .9f}, {PAD, &f_str, fs_c, .8f, 1.1f, .8f, 1}, {LEA, &f_harm, fl_c, 1, 1.2f, 1, 1}, {BRK, &f_brass, fh_c, 1, 1.2f, 1, 1}, END}},
    {4, 0, 0, {{DRM, &p_drums, d_half, 1, 1, .8f, .8f}, {PAD, &f_choir, fc_k, .8f, 1.3f, 1, 1}, {VOX, &f_bell, fe_k, 1, 1, .9f, .9f}, {ARP, &f_kal, fm_v, 1, 1.5f, .7f, .9f}, END}},
    {8, 0, 0, {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &f_slap, fb_c, 1.3f, 1.8f, 1, 1}, {STB, &f_tine, ft_c, 1.3f, 1.6f, .9f, .9f}, {PAD, &f_str, fs_c, 1, 1.2f, .9f, 1}, {LEA, &f_sax, fl_c, 1, 1.2f, 1, 1}, {BRK, &f_brass, fh_c, 1.1f, 1.4f, 1.1f, 1.1f}, {ARP, &f_mar, fm_v, 1, 1, 0, 0}, END}},
    {3, 0, 0, {{DRM, &p_drums, d_hit, 1, 1, .8f, .8f}, {BAS, &f_slap, fb_e, 1, 1, 1, 1}, {STB, &f_tine, fe_e, 1, .8f, 1.1f, 1.1f}, {PAD, &f_glass, "D4,F4,A4,C5" BAR ". . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ", 1, .8f, 1, 1}, {VOX, &f_bell, "D5 - - - - - - - - - - - - - - - . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . ", 1, 1, 1, 1}, END}},
};
// a groove that goes round, to play over
static const sect_t jam[] = {
    {4, 0, 0, {{DRM, &p_drums, d_a, 1, 1, 1, 1}, {BAS, &p_bass, b_a, .9f, 1.2f, .95f, .95f}, END}},
    {4, 0, 0, {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &p_bass, b_a, 1.2f, .9f, .95f, .95f}, {PAD, &p_pad, c_a, .6f, .9f, .55f, .55f}, END}},
};
#if !PICO_ON_DEVICE
// each sound by itself, two bars or four
#define SOLO(bars, ...) {bars, 0, 0, {__VA_ARGS__, END}}
static const sect_t tour[] = {
    SOLO(4, {BAS, &p_bass, b_a, .5f, 2.6f, 1.3f, 1.3f}),
    SOLO(4, {PAD, &p_pad, c_a, .4f, 2.2f, 1.6f, 1.6f}),
    SOLO(4, {ARP, &p_arp, a_a, .6f, 2.0f, 1.3f, 1.3f}),
    SOLO(4, {LEA, &p_lead, l_b, 1, 1.5f, 1.3f, 1.3f}),
    SOLO(4, {STB, &p_keys, e_a, 1, 1, 1.4f, 1.4f}),
    SOLO(4, {DRM, &p_drums, d_b, 1, 1, 1, 1}),
    SOLO(2, {VOX, &p_choir, v_c, 1, 1, 1.6f, 1.6f}),
    SOLO(4, {BRK, &p_break, k_fwd, 1, 1, 1.2f, 1.2f}),
    SOLO(4, {BRK, &p_break, k_cut, 1, 1, 1.2f, 1.2f}),
    SOLO(2, {STB, &p_stab, s_c, 1, 1.6f, 1.4f, 1.4f}),
    SOLO(1, {STB, &p_parrot, "C4 . . . . . . . . . . . . . . .", 1, 1, 1, 1}),
};
#else
#define tour jam
#endif
// ---- playing it -------------------------------------------------------------
static const char *skip(const char *s) { while (*s == ' ') s++; return s; }
static const char *next(const char *s) { while (*s && *s != ' ') s++; return skip(s); }
static int name(const char **sp) {
    static const int8_t semi[7] = {9, 11, 0, 2, 4, 5, 7}; const char *s = *sp; int n = semi[*s++ - 'A'];
    if (*s == '#') { n++; s++; } else if (*s == 'b') { n--; s++; }
    n += 12 * (*s++ - '0' + 1); *sp = s; return n;
}
static void sect_in(song_t *s) {
    const sect_t *c = &((const sect_t *)s->tab)[s->sect]; uint8_t used = 0;
    for (const part_t *p = c->part; p->t != 0xFF; p++) { if (memcmp(&s->q->patch[p->t], p->p, sizeof *p->p)) { if (p->t != DRM) sq_off(s->q, p->t, -1); s->q->patch[p->t] = *p->p; } used |= (uint8_t)(1 << p->t); }
    for (int t = 0; t < SQ_LIVE; t++) if (!(used >> t & 1)) sq_off(s->q, t, -1);
    for (int i = 0; i < 9; i++) { s->cur[i] = NULL; s->once[i] = false; }
    s->step = 0;
}
void song_start(song_t *s, sq_t *q, int which) {
    memset(s, 0, sizeof *s); s->q = q; s->round = which == SONG_JAM;
    if (which == SONG_FM) for (int i = 0; i < F_N; i++) for (int k = 0; k < 64; k++) { const uint8_t *const b = fm_banks[k / 32] + k % 32 * FM_PACKED; if (!memcmp(b + 118, fs_n[i], strlen(fs_n[i]))) { fm_unpack(&fs[i], b); break; } }
    s->tab = which == SONG_FM ? fmsong : which == SONG_TOUR ? tour : which == SONG_JAM ? jam : song;
    s->nsect = which == SONG_FM ? sizeof fmsong / sizeof *fmsong : which == SONG_TOUR ? sizeof tour / sizeof *tour : which == SONG_JAM ? sizeof jam / sizeof *jam : sizeof song / sizeof *song;
    s->steplen = 60.f / SONG_BPM / 4.f * q->sr; sq_tempo(q, SONG_BPM, .75f, .42f); sect_in(s);
}
void song_stop(song_t *s) { s->done = true; for (int t = 0; t < SQ_LIVE; t++) sq_off(s->q, t, -1); s->q->crush = 0; }
const char *song_part(const song_t *s) {
    static const char *const n[] = {"INTRO", "VERSE", "VERSE", "CHORUS", "BREAK", "CHORUS", "ENDING"};
    return s->tab == song || s->tab == fmsong ? n[s->sect < 7 ? s->sect : 6] : s->tab == jam ? "JAM" : "SOUNDS";
}
int song_beat(const song_t *s) { return s->done ? -1 : s->step ? (s->step - 1) / 4 % 4 : 0; }
// ---- the samples, unpacked to where they're played from ---------------------
static int16_t ulaw(uint8_t b) { b = (uint8_t)~b; const int v = ((((b & 15) << 3) + 132) << (b >> 4 & 7)) - 132; return (int16_t)(b & 128 ? -v : v); }
uint32_t song_samples(int16_t *at) {
    int16_t *w = at;
    for (unsigned i = 0; i < sizeof samples / sizeof *samples; i++) { samples[i].s->d = w; for (uint32_t k = 0; k < samples[i].s->n; k++) *w++ = ulaw(samples[i].p[k]); }
    return (uint32_t)(w - at);
}
// ---- the sounds to play -------------------------------------------------------
const song_sound_t song_sounds[] = {
    {"LEAD", &p_lead, SND_NOTES, 62, 1.25f}, {"BASS", &p_bass, SND_NOTES, 38, 1.15f}, {"KEYS", &p_keys, SND_NOTES, 62, 2.0f}, {"PAD", &p_pad, SND_CHORDS, 0, 1.5f},
    {"PLUCK", &p_arp, SND_NOTES, 62, 1.5f}, {"CHOIR", &p_choir, SND_NOTES, 50, 1.3f}, {"STAB", &p_stab, SND_NOTES, 50, 1.1f}, {"HEY", &p_hey, SND_NOTES, 53, 1.1f},
    {"BREAK", &p_break, SND_SLICES, 36, 1.2f}, {"PARROT", &p_parrot, SND_NOTES, 50, 1.1f}, {"DRUMS", &p_drums, SND_DRUMS, 36, 1.1f},
};
const int song_nsounds = sizeof song_sounds / sizeof *song_sounds;
void song_run(song_t *s) {
    if (s->done) return;
    sq_t *q = s->q; const sect_t *c = &((const sect_t *)s->tab)[s->sect];
    s->left -= SQ_BLOCK;
    if (s->left > 0) return;
    if (s->step == c->bars * 16) { if (++s->sect == s->nsect) { if (!s->round) { song_stop(s); return; } s->sect = 0; } sect_in(s); c = &((const sect_t *)s->tab)[s->sect]; }
    s->left += s->steplen * (s->step & 1 ? 1.f - SWING : 1.f + SWING);
    const float at = (float)s->step / (float)(c->bars * 16);
    q->crush = c->crush0 + (c->crush1 - c->crush0) * (at * 1.6f > 1 ? 1 : at * 1.6f);
    for (const part_t *p = c->part; p->t != 0xFF; p++) {
        q->cutmul[p->t] = p->cut0 * powf(p->cut1 / p->cut0, at); q->lev[p->t] = p->lev0 + (p->lev1 - p->lev0) * at;
        const int i = (int)(p - c->part);
        // a short one-shot (a stab part under two bars) plays once; everything else goes round
        if (!s->cur[i]) s->cur[i] = skip(p->s); else if (!s->once[i]) { s->cur[i] = next(s->cur[i]); if (!*s->cur[i]) { if (p->t == STB && s->step < 32) { s->once[i] = true; if (p->p != &p_parrot) sq_off(q, p->t, -1); } else s->cur[i] = skip(p->s); } }
        if (s->once[i]) continue;
        const char *k = s->cur[i];
        if (*k == '-') continue;
        const bool slide = *k == '~'; if (slide) k++;
        if (p->t != DRM && !slide && p->p != &p_parrot) sq_off(q, p->t, -1);
        if (*k == '.') continue;
        const char *e = k; while (*e && *e != ' ') e++;
        float vel = .78f; if (e[-1] == '!') vel = 1.f; else if (e[-1] == '?') vel = .5f;
        while (k < e) {
            if (p->t == DRM) { static const char L[] = "kschoLmrx"; const char *f = *k == 'l' ? L + 5 : strchr(L, *k); float v = vel; if (k[1] == '!') v = 1.f; else if (k[1] == '?') v = .5f; else v = .78f; if (f) sq_on(q, DRM, 36 + (int)(f - L), v); k++; }
            else sq_on(q, p->t, name(&k), vel);
            while (k < e && (*k == '!' || *k == '?' || *k == ',')) k++;
        }
    }
    s->step++;
}
