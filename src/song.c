#include "song.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "samples.h"
#include "fmbanks.h"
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
    {5300, 0,   .1f,  7350, .5f, .05f, .30f, 7000, 2.2f, 0, .075f, .85f, 3, 1.2f, .26f, .06f, 0}, // j sleigh bells (the Christmas song's: not one of the drums to play)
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
// ---- patterns: a token a 16th. Notes, or k s c h o l m r x j for drums, joined by commas;
// - holds, . rests, ~ slides in, ! louder, ? softer, :n lasts n of them
static const char *const d_a = "k!,h . h? . s!,h . h? k k?,h k h . s!,h . o? ."
    " k!,h . h? . s!,h . h? k h k h? . s!,h s? k,o? .";
static const char *const d_b = "k!,h . h h? s!,c,h . h k h k h h? s!,c,h . h,o? k?"
    " k!,h . h h? s!,c,h . h k h k h k? s!,c,h s? k,o? s?";
static const char *const d_fill = "k!,h . h? . s!,h . h? k m! m l! . s! s s! s!";
static const char *const d_half = "k! .:7 r . . r .:4" " . . k .:5 r? . r .:5";
static const char *const d_hit = "k!,x! .:47 ";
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
static const char *const c_a = "D3,F3,C4,E4:16 Bb2,F3,A3,D4:16 "
    "G2,F3,A3,Bb3:16 A2,G3,D4,E4:8 A2,G3,C#4,E4:8 ";
static const char *const c_b = "F3,A3,C4,G4:16 E3,G3,C4,D4:16 "
    "D3,F3,C4,E4:16 Bb2,F3,A3,C4:16 ";
static const char *const a_a =
    "D4! A4 F4 C5! A4 F4 E5! C5 D4 A4! F4 C5 A4! E4 C5 F4 " "D4! A4 F4 Bb4! A4 F4 D5! Bb4 D4 A4! F4 Bb4 A4! D4 C5 F4 "
    "D4! Bb4 G4 A4! Bb4 G4 D5! A4 D4 Bb4! F4 A4 G4! D4 Bb4 F4 " "E4! A4 G4 D5! A4 G4 E5! D5 C#4 A4! E4 G4 C#5! E4 A4 G4 ";
static const char *const l_b =
    "C5!:4 A4 - G4 - A4:5 . F4 G4 " "G4!:4 E4 - D4 - E4 - ~G4:5 . "
    "F4!:3 A4:3 D5:4 C5 - A4 - G4 - " "A4!:8 G4 - F4 - ~E4 - F4 - "
    "C5!:4 D5 - C5 - A4:5 . A4 C5 " "D5!:4 C5 - G4 - E4:6 . . "
    "F5!:3 E5:3 D5:4 C5 - D5 - A4 - " "C5!:4 Bb4 - A4 - G4 - ~A4:6 ";
static const char *const v_brk = "D4:12 .:4 F4:10 ~D4:4 . . " "Bb3:12 .:4 C#4:8 E4:8 ";
static const char *const v_c = "F4:16 G4:16 " "A4:16 F4:16 ";
static const char *const h_brk = ".:10 C4 .:15 C4 .:3 Eb4? . " ".:10 C4 .:5 C4 . . C4 . . C4 . C4 . C4 . D4 D4 E4 F4 ";
// slices of the break, played as they were, then cut up (C2 is slice 0)
static const char *const k_fwd = "C2 C#2 D2 D#2 E2 F2 F#2 G2 G#2 A2 A#2 B2 C3 C#3 D3 D#3 " "C2 C#2 D2 C2 E2 F2 A#2 G2 A#2 A2 E2 B2 C3 D3 C3 C3 ";
static const char *const k_cut = "C2 C2 D2 G2 E2 F2 F#2 A#2 C2 A2 A#2 E2 C3 C#3 D3 D#3 " "C2 C#2 C2 C2 E2 E2 F#2 G2 G#2 A#2 A#2 B2 E2 E2 C3 C3 ";
static const char *const s_c = ".:3 F3 . . F3 .:12 E3 . . E3 .:6 G3 . . " ".:3 D3 . . D3 .:12 Bb2 . . Bb2 .:3 C3 .:5 ";
static const char *const e_a = "D4,F4,C5,E5:4 . . D4,F4,C5 - .:4 E5? - D5? - " "Bb3,F4,A4,D5:4 . . Bb3,F4,A4 - .:4 C5? - A4? - "
    "G3,F4,A4,Bb4:4 . . G3,F4,Bb4 - .:4 D5? - Bb4? - " "A3,G4,D5,E5:4 . . A3,G4,D5 - . . A3,G4,C#5,E5:6 ";
static const char *const end_c = "D3,F3,C4,E4,A4:24 .:24 ";
static const char *const end_b = "D2!:20 .:28 ";
typedef struct { uint8_t t; const sq_patch_t *p; const char *s; float cut0, cut1, lev0, lev1; } part_t;
typedef struct { uint8_t bars; float crush0, crush1; const part_t *part; int8_t tr; float slow; } sect_t;        // tr: semitones up; slow: a step is that much longer by the end
#define END {0xFF, 0, 0, 0, 0, 0, 0}
static const part_t song0[] = {{PAD, &p_pad, c_a, .35f, 1.3f, .7f, 1}, {ARP, &p_arp, a_a, .45f, 1.1f, .0f, .9f}, {STB, &p_parrot, "C4", 1, 1, .4f, .4f}, END};
static const part_t song1[] = {{DRM, &p_drums, d_a, 1, 1, 1, 1}, {BAS, &p_bass, b_a, .8f, 1.1f, 1, 1}, {PAD, &p_pad, c_a, 1, 1, .75f, .75f}, {ARP, &p_arp, a_a, 1, 1.2f, .7f, .7f}, {STB, &p_keys, e_a, 1, 1, 1, 1}, END};
static const part_t song2[] = {{DRM, &p_drums, d_fill, 1, 1, 1, 1}, {BAS, &p_bass, "A1! . A1 A2 . A1 . C#2 . ~E2 . A1? G2 . E2 ~C#2", 1.1f, 1.8f, 1, 1}, {PAD, &p_pad, "A2,G3,D4,E4:8 A2,G3,C#4,E4:8", 1, 1.6f, .75f, .75f}, {ARP, &p_arp, "E4! A4 G4 D5! A4 G4 E5! D5 C#4 A4! E4 G4 C#5! E4 A4 G4", 1.2f, 2.0f, .7f, .8f}, {STB, &p_keys, "A3,G4,D5,E5:4 . . A3,G4,D5 - . . A3,G4,C#5,E5:6", 1, 1, 1, 1}, END};
static const part_t song3[] = {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &p_bass, b_b, 1.1f, 1.3f, 1, 1}, {PAD, &p_pad, c_b, 1.1f, 1.4f, .85f, .85f}, {LEA, &p_lead, l_b, .85f, 1.25f, 1, 1}, END};
static const part_t song4[] = {{DRM, &p_drums, d_half, 1, 1, .8f, .8f}, {VOX, &p_choir, v_brk, 1, 1, 1, 1}, {BRK, &p_break, k_fwd, .10f, 1.0f, .8f, .9f}, {STB, &p_hey, h_brk, 1, 1, .8f, .9f}, {PAD, &p_pad, c_a, .5f, 2.2f, .5f, .9f}, END};
static const part_t song5[] = {{DRM, &p_drums, d_b, 1, 1, .95f, .95f}, {BAS, &p_bass, b_b, 1.4f, 2.0f, 1, 1}, {BRK, &p_break, k_cut, 1, 1, .55f, .55f}, {LEA, &p_lead, l_b, 1.3f, 1.7f, 1, 1}, {VOX, &p_choir, v_c, 1, 1, .7f, .7f}, {STB, &p_stab, s_c, 1, 1.5f, .9f, .9f}, {PAD, &p_pad, c_b, 1.2f, 1.2f, .5f, .5f}, END};
static const part_t song6[] = {{DRM, &p_drums, d_hit, 1, 1, 1, 1}, {BAS, &p_bass, end_b, 1.4f, .5f, 1, 1}, {PAD, &p_pad, end_c, 1.6f, .3f, 1, 1}, {STB, &p_parrot, ".:24 C4", 1, 1, .6f, .6f}, END};
static const sect_t song[] = {{4, 0, 0, song0, 0, 0}, {3, 0, 0, song1, 0, 0}, {1, 0, 0, song2, 0, 0}, {8, 0, 0, song3, 0, 0}, {4, .55f, 0, song4, 0, 0}, {8, 0, 0, song5, 0, 0}, {3, 0, 0, song6, 0, 0}};
// ---- the FM song: every sound but the drums has six operators -------------------
enum { F_TINE, F_SLAP, F_STR, F_MAR, F_FLUTE, F_HARM, F_BRASS, F_CHOIR, F_BELL, F_KAL, F_GLASS, F_SAX, F_N };
static fm_patch_t fs[F_N];
static const char *const fs_n[F_N] = {"TINE PIANO", "SLAP BASS", "STRINGS", "MARIMBA", "FLUTE", "HARMONICA", "BRASS HIT", "CHOIR AH", "TUBE BELL", "KALIMBA", "GLASS PAD", "SAX"};
#define FM6(n, ...) {.type = SQ_FM, .op6 = &fs[n], __VA_ARGS__}
static const sq_patch_t f_tine = FM6(F_TINE, .level = .21f, .fx_chorus = 1, .rev = .22f, .dly = .08f, .duck = .20f), f_slap = FM6(F_SLAP, .mono = 1, .level = .28f, .duck = .25f),
    f_str = FM6(F_STR, .level = .25f, .rev = .40f, .duck = .30f), f_mar = FM6(F_MAR, .level = .42f, .rev = .25f, .dly = .30f, .duck = .1f), f_flute = FM6(F_FLUTE, .mono = 1, .level = .55f, .rev = .35f, .dly = .28f),
    f_harm = FM6(F_HARM, .mono = 1, .level = .36f, .rev = .30f, .dly = .30f), f_brass = FM6(F_BRASS, .level = .32f, .rev = .30f, .dly = .15f), f_choir = FM6(F_CHOIR, .level = .31f, .rev = .50f),
    f_bell = FM6(F_BELL, .level = .28f, .rev = .45f, .dly = .35f), f_kal = FM6(F_KAL, .level = .50f, .rev = .30f, .dly = .40f), f_glass = FM6(F_GLASS, .level = .30f, .rev = .50f, .duck = .3f), f_sax = FM6(F_SAX, .mono = 1, .level = .30f, .rev = .30f, .dly = .30f);
#define BAR ":16 "
#define HALF ":8 "
static const char *const ft_i = "C4,E4,F4,A4" BAR "Bb3,D4,F4,A4" BAR "A3,C4,D4,F4" BAR "G3,D4,E4,A4" HALF "G3,C#4,E4,A4" HALF;
static const char *const ft_v =
    "C4,E4,F4,A4!:4 . . C4,E4,F4,A4? - . . C4,E4,F4,A4:4 . . " "Bb3,D4,F4,A4!:4 . . Bb3,D4,F4,A4? - . . Bb3,D4,F4,A4:4 . . "
    "A3,C4,D4,F4!:4 . . A3,C4,D4,F4? - . . A3,C4,D4,F4:4 . . " "G3,D4,E4,A4!:4 . . G3,D4,E4,A4? - . . G3,C#4,E4,A4:4 . . ";
static const char *const ft_c =
    "D4,F4,A4,C5!:3 .:3 D4,F4,A4,C5?:3 . . D4,F4,A4,C5:3 . . " "C#4,E4,G4,Bb4!:3 .:3 C#4,E4,G4,Bb4?:3 . . C#4,E4,G4,Bb4:3 . . "
    "C4,E4,F4,A4!:3 .:3 C4,E4,F4,A4?:3 . . C4,E4,F4,A4:3 . . " "Bb3,D4,Eb4,G4!:3 .:3 Bb3,D4,Eb4,G4? - A3,D4,Eb4,G4!:4 .:4 ";
static const char *const fb_v = "D3! . . D3? . D4 . . D3! . A3? . C4 . A3 . " "G2! . . G2? . G3 . . G2! . D3? . F3 . D3 . " "Bb2! . . Bb2? . Bb3 . . Bb2! . F3? . A3 . F3 . " "A2! . . A2? . A3 . . A2! . E3? . G3 . C#3 . ";
static const char *const fb_c = "Bb2! - . Bb3 . Bb2? Bb3 . Bb2! - . F3 . A3 Bb3 . " "A2! - . A3 . A2? A3 . A2! - . E3 . G3 A3 . " "D3! - . D4 . D3? D4 . D3! - . A3 . C4 D4 . " "C3! - . C4 . C3? C4 . F2! - . F3 . A3 C4 . ";
static const char *const fs_c = "A3,D4,F4" BAR "G3,C#4,E4" BAR "F3,C4,E4" BAR "G3,Bb3,Eb4" HALF "A3,C4,Eb4" HALF;
static const char *const fm_v = "D5! . A4 . F5 . A4 C5! . E5 . A4 . D5 . A4? " "D5! . Bb4 . F5 . Bb4 A4! . D5 . Bb4 . G5 . D5? " "D5! . Bb4 . F5 . A4 C5! . D5 . A4 . F5 . C5? " "E5! . A4 . G5 . A4 D5! . E5 . C#5 . G5 . E5? ";
static const char *const ff_v = "A5:6 G5 - F5:4 E5 - D5 - " "D5:8 . . F5 - A5 - G5 - " "F5:4 D5:4 C5 - D5 - F5 - A5 - " "G5:6 E5 - C#5:6 . . ";
static const char *const fl_c =
    "A4 - C5 - D5:4 . . C5 - A4 - G4 - " "G4:3 E4:3 C#4 - E4 - G4 - Bb4 - A4 - " "A4:6 F4 - G4 - A4:4 . . " "Bb4:3 A4:3 G4 - A4 - F4 - Eb4 - C4 - "
    "D4 - F4 - A4:4 . . C5 - D5 - F5 - " "E5:3 C#5:3 A4 - G4 - Bb4 - C#5 - E5 - " "F5:4 E5 - D5 - C5 - A4:6 " "G4 - Bb4 - D5:4 C5 - A4:4 . . ";
static const char *const fh_c = ".:16 " ".:14 E4,G4,C#5! - " ". - .:14 " ".:12 D4,G4,Bb4! . Eb4,G4,A4! . ";
static const char *const fc_k = "D4,F4,A4,C5" BAR "Bb3,D4,F4,A4" BAR "G3,Bb3,D4,F4" BAR "A3,C#4,E4,G4" BAR;
static const char *const fe_k = "D5:8 A5:8 " "F5:8 D5:8 " "Bb4:8 G5:8 " "A5:8 C#5:8 ";
static const char *const fe_e = "D4,A4,C5,F5" BAR ".:32 ", *const fb_e = "D3!:12 .:35 ";
static const part_t fmsong0[] = {{STB, &f_tine, ft_i, .8f, 1.1f, 1, 1}, {PAD, &f_glass, fc_k, .7f, 1.2f, .4f, 1}, {ARP, &f_kal, fm_v, 1, 1, 0, 1}, {VOX, &f_bell, "D5:16 .:48", 1, 1, 1, 1}, END};
static const part_t fmsong1[] = {{DRM, &p_drums, d_a, 1, 1, .9f, .9f}, {BAS, &f_slap, fb_v, 1, 1.2f, 1, 1}, {STB, &f_tine, ft_v, 1, 1.3f, 1, 1}, {ARP, &f_mar, fm_v, 1, 1, .8f, .8f}, END};
static const part_t fmsong2[] = {{DRM, &p_drums, d_a, 1, 1, .95f, .95f}, {BAS, &f_slap, fb_v, 1.1f, 1.4f, 1, 1}, {STB, &f_tine, ft_v, 1.1f, 1.4f, .9f, .9f}, {ARP, &f_mar, fm_v, 1, 1, .6f, .6f}, {LEA, &f_flute, ff_v, 1, 1, 1, 1}, END};
static const part_t fmsong3[] = {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &f_slap, fb_c, 1.2f, 1.5f, 1, 1}, {STB, &f_tine, ft_c, 1.2f, 1.4f, .9f, .9f}, {PAD, &f_str, fs_c, .8f, 1.1f, .8f, 1}, {LEA, &f_harm, fl_c, 1, 1.2f, 1, 1}, {BRK, &f_brass, fh_c, 1, 1.2f, 1, 1}, END};
static const part_t fmsong4[] = {{DRM, &p_drums, d_half, 1, 1, .8f, .8f}, {PAD, &f_choir, fc_k, .8f, 1.3f, 1, 1}, {VOX, &f_bell, fe_k, 1, 1, .9f, .9f}, {ARP, &f_kal, fm_v, 1, 1.5f, .7f, .9f}, END};
static const part_t fmsong5[] = {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &f_slap, fb_c, 1.3f, 1.8f, 1, 1}, {STB, &f_tine, ft_c, 1.3f, 1.6f, .9f, .9f}, {PAD, &f_str, fs_c, 1, 1.2f, .9f, 1}, {LEA, &f_sax, fl_c, 1, 1.2f, 1, 1}, {BRK, &f_brass, fh_c, 1.1f, 1.4f, 1.1f, 1.1f}, END};
static const part_t fmsong6[] = {{DRM, &p_drums, d_hit, 1, 1, .8f, .8f}, {BAS, &f_slap, fb_e, 1, 1, 1, 1}, {STB, &f_tine, fe_e, 1, .8f, 1.1f, 1.1f}, {PAD, &f_glass, "D4,F4,A4,C5" BAR ".:32 ", 1, .8f, 1, 1}, {VOX, &f_bell, "D5:16 .:32 ", 1, 1, 1, 1}, END};
static const sect_t fmsong[] = {{4, 0, 0, fmsong0, 0, 0}, {4, 0, 0, fmsong1, 0, 0}, {4, 0, 0, fmsong2, 0, 0}, {8, 0, 0, fmsong3, 0, 0}, {4, 0, 0, fmsong4, 0, 0}, {8, 0, 0, fmsong5, 0, 0}, {3, 0, 0, fmsong6, 0, 0}};
// ---- the Christmas one: 150 beats a minute, and a step is a swung eighth (8 a bar, so 16 are two bars) ----------
enum { X_GRAND, X_BASS, X_STR, X_BOX, X_FLUTE, X_VIBES, X_HORN, X_CHOIR, X_BELL, X_GLOCK, X_HARP, X_TIMP };       // (2, 4, 7 and 8 are the FM song's too)
static const char *const xs_n[F_N] = {"GRAND", "SOLID BASS", "STRINGS", "MUSIC BOX", "FLUTE", "VIBES", "HORN SOLO", "CHOIR AH", "TUBE BELL", "GLOCK", "HARP", "TIMPANI"};
static const sq_patch_t x_drums = {.type = SQ_DRUMS, .kit = kit, .kitn = 10, .level = .50f, .rev = .14f}, x_grand = FM6(X_GRAND, .level = .155f, .rev = .22f), x_bass = FM6(X_BASS, .mono = 1, .level = .42f, .rev = .04f),
    x_str = FM6(X_STR, .level = .155f, .rev = .45f), x_box = FM6(X_BOX, .level = .60f, .rev = .35f, .dly = .22f), x_vibes = FM6(X_VIBES, .level = .54f, .rev = .30f, .dly = .15f), x_horn = FM6(X_HORN, .mono = 1, .level = .36f, .rev = .35f, .dly = .10f),
    x_glock = FM6(X_GLOCK, .level = .36f, .rev = .40f, .dly = .15f), x_harp = FM6(X_HARP, .level = .19f, .rev = .40f, .dly = .15f), x_timp = FM6(X_TIMP, .level = .45f, .rev = .40f);
// drums: what's after | is the section's last bar
static const char *const xd_i = "j! . j? . | j! . j? . m,j m? l,j l", *const xd_v = "k,j! . r,j? . k,j . r,j? h? | k,j! . r,j . s?,j s? s,j s", *const xd_w = "k!,j! . s,j . k,j k? s,j h? | k!,j! . s,j s? m,j m l,j l";
static const char *const xd_c = "k!,j! h? s!,j h? k!,j k? s!,j h? | k!,j! h? s!,j s s,j s m!,j l!", *const xd_b = "k,j! . j? . j . j? . | k,j! j? j j? j! j j! j!";
static const char *const xd_e = "k!,j! . s,j . k,j . s,j . k!,j! . s,j . k,j . m,j l k!,j! . j? . j . j? . k,j! . j? . j j? j j k!,x!,j! j? j j? j j? j? j? .:8";
// the verses: F, A7 over E, D minor 7, F7 over C, B flat, B flat minor 6, and home
#define X_V "C4:2 F4:2 A4!:3 G4 " "G4:2 E4:2 C#4:3 . " "D4:2 F4:2 C5!:3 A4 " "A4:2 G4 F4 Eb4:3 . " "D4:2 F4:2 Bb4!:3 A4 " "G4:2 F4:2 Db4:3 . "
static const char *const xl_v = X_V "C4 F4 A4:2 F#4:2 A4:2 " "Bb4!:3 G4 E4:2 .:2 ", *const xl_w = X_V "Bb4:2 D5!:2 C5 Bb4 G4 E4 " "F4:4 . F4 A4 C5 ";
#define OOM(c) ".:2 " c " .:3 " c " . "
#define OOM2(c, d) ".:2 " c " .:3 " d " . "
#define X_P OOM("F3,A3,C4") OOM("E3,G3,C#4") OOM("F3,C4,D4") OOM("Eb3,A3,C4") OOM("F3,Bb3,D4") OOM("G3,Bb3,Db4")
static const char *const xp_v = X_P OOM2("F3,A3,C4", "F#3,C4,D4") OOM2("F3,Bb3,D4", "E3,Bb3,C4"), *const xp_w = X_P OOM2("F3,Bb3,D4", "E3,Bb3,C4") OOM2("F3,A3,C4", "Eb3,A3,C4");
#define X_B "F3!:3 . C3:3 . " "E3!:3 . A2:3 . " "D3!:3 . A2:3 . " "C3!:3 . A2:3 . " "Bb2!:3 . F3:3 . " "Bb2!:3 . Db3:3 . "
static const char *const xb_v = X_B "C3!:3 . D3:3 . " "G2!:3 . C3:2 D3 E3 ", *const xb_w = X_B "G2!:3 . C3:3 . " "F3!:3 . F3:2 Eb3 C3 ";
static const char *const xa_v = "C4 F4 A4 F4 C5 A4 F4 A4 " "C#4 E4 G4 E4 A4 G4 E4 G4 " "D4 F4 A4 F4 C5 A4 F4 A4 " "C4 Eb4 A4 Eb4 C5 A4 Eb4 A4 " "D4 F4 Bb4 F4 D5 Bb4 F4 Bb4 " "Db4 F4 G4 F4 Db5 G4 F4 G4 " "C4 F4 A4 C5 D4 F#4 A4 C5 " "D4 G4 Bb4 D5 E4 G4 Bb4 C5 ";
static const char *const xc_w = "A3,C4,F4:8 " "G3,C#4,E4:8 " "A3,C4,F4:8 " "A3,C4,Eb4:8 " "Bb3,D4,F4:8 " "Bb3,Db4,G4:8 " "Bb3,D4,G4:4 Bb3,E4,G4:4 " "A3,C4,F4:4 A3,C4,Eb4:4 ";
// the chorus, in on the fourth: the tune, a line under it, strings over it, a walking bass, and bells
static const char *const xl_c = "D5!:3 C5 D5:3 Bb4 " "D5:2 F5!:4 .:2 " "C5!:3 Bb4 C5:3 A4 " "C5:2 A4:4 .:2 " "B4!:3 A4 B4:3 G4 " "Bb4:2 D5!:2 C5:2 E4:2 " "A4:6 .:10 "
    "D5!:3 C5 D5:3 F5 " "G5!:2 F5:2 Db5:3 . " "C5!:3 Bb4 C5:3 A4 " "F#4:2 A4:2 C5:2 Eb5!:2 " "D5!:3 C5 Bb4:2 G4:2 " "C5!:2 D5:2 E5!:3 C5 " "F5!:12 .:4 ";
static const char *const xh_c = "Bb4:3 A4 Bb4:3 F4 " "B4:2 D5:4 .:2 " "A4:3 G4 A4:3 F4 " "A4:2 F#4:4 .:2 " "G4:3 F4 G4:3 D4 " "G4:2 Bb4:2 G4:2 C4:2 " "F4:6 .:10 "
    "Bb4:3 A4 Bb4:3 D5 " "Db5:4 Bb4:3 . " "A4:3 G4 A4:3 F4 " "D4:2 F#4:2 A4:2 C5:2 " "Bb4:3 A4 G4:2 D4:2 " "G4:2 Bb4:2 C5:3 G4 " "A4:12 .:4 ";
static const char *const xs_c = "D4,F5:8 " "D4,Ab5:8 " "C4,A5:8 " "C4,F#5:4 C4,A5:4 " "B3,G5:4 B3,F5:4 " "Bb3,E5:4 Bb3,G5:4 " "A3,A5:4 C4,C6:4 " "Eb4,C6:4 Eb4,A5:4 "
    "D4,D6:8 " "Db4,Db6:8 " "C4,C6:8 " "C4,C6:4 C4,Eb6:4 " "Bb3,D6:4 Bb3,Bb5:4 " "Bb3,Bb5:4 Bb3,G5:4 " "A3,A5:8 " "C4,F5:6 .:2 ";
static const char *const xp_c = OOM("F3,D4") OOM("F3,D4") OOM("F3,C4") OOM("F#3,C4") OOM("F3,B3") OOM("E3,Bb3") OOM("A3,C4") OOM("Eb3,A3")
    OOM("F3,D4") OOM("G3,Db4") OOM("F3,C4") OOM("F#3,C4") OOM("F3,Bb3") OOM("E3,Bb3") OOM("A3,C4") OOM2("F3,A3", "Eb3,A3");
static const char *const xb_c = "Bb2!:2 D3:2 F3:2 Bb2:2 " "B2!:2 D3:2 F3:2 B2:2 " "C3!:2 F3:2 A3:2 C#3:2 " "D3!:2 C3:2 A2:2 Ab2:2 " "G2!:2 B2:2 D3:2 Db3:2 " "C3!:2 E3:2 G3:2 E3:2 " "F3!:2 C3:2 A2:2 C3:2 " "F3!:2 Eb3:2 C3:2 A2:2 "
    "Bb2!:2 D3:2 F3:2 Bb2:2 " "Bb2!:2 Db3:2 F3:2 Db3:2 " "C3!:2 F3:2 A3:2 C#3:2 " "D3!:2 F#3:2 A3:2 Ab3:2 " "G3!:2 D3:2 Bb2:2 Db3:2 " "C3!:2 E3:2 G3:2 C3:2 " "F3!:2 C3:2 D3:2 E3:2 " "F3!:2 Eb3:2 C3:2 A2:2 ";
static const char *const xt_c = "F5!:4 D5:4 " "F5:8 " "F5!:4 C5:4 " "D5:8 " "G5!:4 D5:4 " "E5:8 " "F5!:2 E5:2 D5:2 C5:2 " "Eb5!:2 D5:2 C5:2 A4:2 "
    "D5!:4 F5:4 " "Db5:8 " "C5!:4 F5:4 " "A4:8 " "D5!:4 G5:4 " "E5:4 G5:4 " "F5!:2 E5:2 D5:2 C5:2 " "Bb4:2 A4:2 G4:2 F4:2 ";
static const char *const xh_i = "Bb3 F4 Bb4 D5:5 " "B3 F4 Ab4 D5:5 " "C4 F4 A4 C5:5 " "D4 F#4 A4 C5:5 " "G3 D4 F4 B4:5 " "C4 E4 G4 Bb4:5 " "F3 C4 F4 A4:5 " "Eb4 A4 C5 F5 Eb5 C5 A4 F4 ";
// the break: D minor, and two fives on the way up to G
static const char *const xl_b = "A4!:6 G4 F4 " "E4:6 .:2 " "D4:2 F4:2 Bb4!:4 " "A4:6 .:2 " "G4!:3 A4 Bb4:2 D5:2 " "C5!:4 Bb4:2 G4:2 " "C5:4 D5:2 F#5:2 " "F5!:6 D5:2 ";
static const char *const xc_b = "A3,D4,F4:8 " "G3,C4,E4:8 " "F3,Bb3,D4:8 " "F3,A3,C4:8 " "G3,Bb3,D4:8 " "G3,Bb3,E4:8 " "G3,C4,E4:4 F#3,C4,D4:4 " "F3,C4,D4:4 F3,B3,D4:4 ";
static const char *const xt_b = "D5!:4 A4:4 " "C5:4 E5:4 " "D5!:4 Bb4:4 " "C5:4 F5:4 " "D5!:4 Bb4:4 " "C5:4 E5:4 " "A4!:4 D5:4 " "F5:2 D5:2 B4:2 G4:2 ";
static const char *const xb_b = "D3!:8 A2:8 Bb2!:8 A2:8 G2!:8 C3:8 A2!:4 D3:4 D3:4 G2:2 B2:2 ";
static const char *const xa_b = "D4 F4 A4 D5 F5 D5 A4 F4 " "C4 E4 G4 C5 E5 C5 G4 E4 " "D4 F4 Bb4 D5 F5 D5 Bb4 F4 " "C4 F4 A4 C5 F5 C5 A4 F4 " "D4 G4 Bb4 D5 G5 D5 Bb4 G4 " "E4 G4 Bb4 C5 E5 C5 Bb4 G4 " "E4 G4 C5 E5 D4 F#4 A4 C5 " "F4 A4 C5 D5 F4 G4 B4 D5 ";
static const char *const xk_b = ".:48 A3:4 D3:4 G3? G3? G3? G3 G3 G3 G3! G3! ";
// the ending: the last line again, slower, through B flat minor
static const char *const xl_e = "D5!:3 C5 Bb4:2 G4:2 " "C5!:2 D5:2 E5!:4 " "F5!:8 " "F5:4 G5:4 " "A5!:12 .:4 ", *const xh_e = "Bb4:3 A4 G4:2 D4:2 " "G4:2 Bb4:2 C5:4 " "A4:8 Db5:8 C5:12 .:4 ";
static const char *const xs_e = "Bb3,D6:4 Bb3,Bb5:4 Bb3,Bb5:4 Bb3,G5:4 A3,A5:8 Db4,Bb5:8 C4,A5:12 .:4 ", *const xt_e = "D5!:8 E5:8 F5!:4 C5:4 Db5:4 F5:4 F5!:16 ", *const xb_e = "G2!:4 D3:4 C3!:4 E3:4 F3!:4 C3:4 Bb2!:4 Db3:4 F3!:12 .:4 ";
static const char *const xp_e = "F3,Bb3,D4:4 F3,Bb3,D4:4 E3,Bb3,C4:4 E3,Bb3,C4:4 F3,A3,C4:8 F3,Bb3,Db4:8 F3,A3,D4,G4!:12 .:4 ", *const xg_e = "D5!:3 C5 Bb4:2 G4:2 C5:2 D5:2 E5:4 F4 A4 C5 F5 A5 F5 C5 A4 G4 Bb4 Db5 F5 G5 F5 Db5 Bb4 F4 A4 C5 D5 F5 A5:11 ";
static const part_t xmas0[] = {{DRM, &x_drums, xd_i, 1, 1, .1f, 1}, {ARP, &x_box, xl_c, 1, 1, .65f, .8f}, {STB, &x_harp, xh_i, .8f, 1, .6f, .8f}, {PAD, &x_str, xs_c, .7f, 1, 0, .8f}, {VOX, &f_bell, xt_c, 1, 1, .22f, .35f}, END};
static const part_t xmas1[] = {{DRM, &x_drums, xd_v, 1, 1, .9f, .9f}, {BAS, &x_bass, xb_v, 1.8f, 1.8f, 1, 1}, {STB, &x_grand, xp_v, 1, 1, 1, 1}, {ARP, &x_box, xa_v, 1, 1, .35f, .35f}, {LEA, &x_vibes, xl_v, 1, 1, .88f, .88f}, END};
static const part_t xmas2[] = {{DRM, &x_drums, xd_w, 1, 1, .95f, 1}, {BAS, &x_bass, xb_w, 1.8f, 2.0f, 1, 1}, {STB, &x_grand, xp_w, 1, 1, 1, 1}, {PAD, &f_choir, xc_w, .9f, 1.1f, .6f, .8f}, {ARP, &x_glock, xl_w, 1, 1, .9f, .9f}, {LEA, &f_flute, xl_w, 1, 1, 1.2f, 1.2f}, END};
static const part_t xmas3[] = {{DRM, &x_drums, xd_c, 1, 1, 1, 1}, {BAS, &x_bass, xb_c, 2.0f, 2.2f, 1, 1}, {STB, &x_grand, xp_c, 1.1f, 1.1f, 1, 1}, {PAD, &x_str, xs_c, .9f, 1.1f, .9f, 1}, {LEA, &x_horn, xl_c, 1.1f, 1.2f, 1.2f, 1.2f}, {ARP, &x_glock, xl_c, 1, 1, 1, 1}, {VOX, &f_bell, xt_c, 1, 1, .55f, .6f}, END};
static const part_t xmas4[] = {{DRM, &x_drums, xd_b, 1, 1, .7f, 1}, {BAS, &x_bass, xb_b, 1.8f, 1.8f, 1, 1}, {PAD, &f_choir, xc_b, .8f, 1.3f, .8f, .9f}, {LEA, &f_flute, xl_b, 1, 1, 1, 1}, {ARP, &x_box, xa_b, 1, 1, .35f, .45f}, {VOX, &f_bell, xt_b, 1, 1, .6f, .6f}, {BRK, &x_timp, xk_b, 1, 1.2f, 1, 1}, END};
static const part_t xmas5[] = {{DRM, &x_drums, xd_c, 1, 1, 1, 1}, {BAS, &x_bass, xb_c, 2.2f, 2.4f, 1, 1}, {STB, &x_grand, xp_c, 1.1f, 1.2f, 1, 1}, {PAD, &x_str, xs_c, 1, 1.2f, .95f, 1}, {LEA, &x_horn, xl_c, 1.2f, 1.4f, 1.22f, 1.22f}, {BRK, &x_horn, xh_c, 1, 1.2f, .8f, .8f}, {ARP, &x_glock, xl_c, 1, 1, 1, 1}, {VOX, &f_bell, xt_c, 1, 1, .6f, .65f}, END};
static const part_t xmas6[] = {{DRM, &x_drums, xd_e, 1, 1, 1, 1}, {BAS, &x_bass, xb_e, 2.2f, 1.8f, 1, 1}, {STB, &x_grand, xp_e, 1.1f, 1, 1, 1}, {PAD, &x_str, xs_e, 1.1f, .9f, 1, 1}, {LEA, &x_horn, xl_e, 1.3f, 1.1f, 1.1f, 1.1f}, {BRK, &x_horn, xh_e, 1.1f, 1, .8f, .8f}, {ARP, &x_glock, xg_e, 1, 1, 1, 1}, {VOX, &f_bell, xt_e, 1, 1, .8f, 1}, END};
static const sect_t xmas[] = {{4, 0, 0, xmas0, 0, 0}, {4, 0, 0, xmas1, 0, 0}, {4, 0, 0, xmas2, 0, 0}, {8, 0, 0, xmas3, 0, 0}, {4, 0, 0, xmas4, 0, 0}, {8, 0, 0, xmas5, 2, 0}, {3, 0, 0, xmas6, 2, .6f}};
// a groove that goes round, to play over
static const part_t jam0[] = {{DRM, &p_drums, d_a, 1, 1, 1, 1}, {BAS, &p_bass, b_a, .9f, 1.2f, .95f, .95f}, END};
static const part_t jam1[] = {{DRM, &p_drums, d_b, 1, 1, 1, 1}, {BAS, &p_bass, b_a, 1.2f, .9f, .95f, .95f}, {PAD, &p_pad, c_a, .6f, .9f, .55f, .55f}, END};
static const sect_t jam[] = {{4, 0, 0, jam0, 0, 0}, {4, 0, 0, jam1, 0, 0}};
#if !PICO_ON_DEVICE
// each sound by itself, two bars or four
static const part_t tour0[] = {{BAS, &p_bass, b_a, .5f, 2.6f, 1.3f, 1.3f}, END};
static const part_t tour1[] = {{PAD, &p_pad, c_a, .4f, 2.2f, 1.6f, 1.6f}, END};
static const part_t tour2[] = {{ARP, &p_arp, a_a, .6f, 2.0f, 1.3f, 1.3f}, END};
static const part_t tour3[] = {{LEA, &p_lead, l_b, 1, 1.5f, 1.3f, 1.3f}, END};
static const part_t tour4[] = {{STB, &p_keys, e_a, 1, 1, 1.4f, 1.4f}, END};
static const part_t tour5[] = {{DRM, &p_drums, d_b, 1, 1, 1, 1}, END};
static const part_t tour6[] = {{VOX, &p_choir, v_c, 1, 1, 1.6f, 1.6f}, END};
static const part_t tour7[] = {{BRK, &p_break, k_fwd, 1, 1, 1.2f, 1.2f}, END};
static const part_t tour8[] = {{BRK, &p_break, k_cut, 1, 1, 1.2f, 1.2f}, END};
static const part_t tour9[] = {{STB, &p_stab, s_c, 1, 1.6f, 1.4f, 1.4f}, END};
static const part_t tour10[] = {{STB, &p_parrot, "C4 .:15", 1, 1, 1, 1}, END};
static const sect_t tour[] = {{4, 0, 0, tour0, 0, 0}, {4, 0, 0, tour1, 0, 0}, {4, 0, 0, tour2, 0, 0}, {4, 0, 0, tour3, 0, 0}, {4, 0, 0, tour4, 0, 0}, {4, 0, 0, tour5, 0, 0}, {2, 0, 0, tour6, 0, 0}, {4, 0, 0, tour7, 0, 0}, {4, 0, 0, tour8, 0, 0}, {2, 0, 0, tour9, 0, 0}, {1, 0, 0, tour10, 0, 0}};
#else
#define tour jam
#endif
// ---- playing it -------------------------------------------------------------
#define TAB(t) t, sizeof t / sizeof *t
static const struct { const sect_t *tab; uint8_t n, beat; float bpm, swing, echo, back; const char *const *fs; } songs[] = {        // beat: steps of one; echo: in beats
    [SONG_SONG] = {TAB(song), 4, SONG_BPM, .10f, .75f, .42f, NULL}, [SONG_TOUR] = {TAB(tour), 4, SONG_BPM, .10f, .75f, .42f, NULL}, [SONG_JAM] = {TAB(jam), 4, SONG_BPM, .10f, .75f, .42f, NULL},
    [SONG_FM] = {TAB(fmsong), 4, SONG_BPM, .10f, .75f, .42f, fs_n}, [SONG_XMAS] = {TAB(xmas), 2, 150.f, .32f, 1.f, .30f, xs_n},
};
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
    for (int i = 0; i < 9; i++) { s->cur[i] = NULL; s->once[i] = false; s->wait[i] = 0; }
    s->step = 0; s->tr = c->tr;
}
void song_start(song_t *s, sq_t *q, int which) {
    memset(s, 0, sizeof *s); s->q = q; s->round = which == SONG_JAM; s->tab = songs[which].tab; s->nsect = songs[which].n; s->which = (uint8_t)which; s->bpm = songs[which].bpm;
    const char *const *const fn = songs[which].fs;
    if (fn) for (int i = 0; i < F_N; i++) for (int k = 0; k < 64; k++) { const uint8_t *const b = fm_banks[k / 32] + k % 32 * FM_PACKED; if (!memcmp(b + 118, fn[i], strlen(fn[i]))) { fm_unpack(&fs[i], b); break; } }
    s->steplen = 60.f / s->bpm / (float)songs[which].beat * q->sr; sq_tempo(q, s->bpm, songs[which].echo, songs[which].back); sect_in(s);
}
void song_stop(song_t *s) { s->done = true; for (int t = 0; t < SQ_LIVE; t++) sq_off(s->q, t, -1); s->q->crush = 0; }
const char *song_part(const song_t *s) {
    static const char *const n[] = {"INTRO", "VERSE", "VERSE", "CHORUS", "BREAK", "CHORUS", "ENDING"};
    return s->which == SONG_SONG || s->which == SONG_FM || s->which == SONG_XMAS ? n[s->sect < 7 ? s->sect : 6] : s->round ? "JAM" : "SOUNDS";
}
int song_beat(const song_t *s) { return s->done ? -1 : s->step ? (s->step - 1) / songs[s->which].beat % 4 : 0; }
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
    const float at = (float)s->step / (float)(c->bars * 16), sw = songs[s->which].swing;
    s->left += s->steplen * (s->step & 1 ? 1.f - sw : 1.f + sw) * (1.f + c->slow * at);
    q->crush = c->crush0 + (c->crush1 - c->crush0) * (at * 1.6f > 1 ? 1 : at * 1.6f);
    for (const part_t *p = c->part; p->t != 0xFF; p++) {
        q->cutmul[p->t] = p->cut0 * powf(p->cut1 / p->cut0, at); q->lev[p->t] = p->lev0 + (p->lev1 - p->lev0) * at;
        const int i = (int)(p - c->part); if (s->wait[i]) { s->wait[i]--; continue; }
        // a short one-shot (a stab part under two bars) plays once; everything else goes round
        const char *fill = p->t == DRM && s->step == c->bars * 16 - 8 ? strchr(p->s, '|') : NULL;
        if (fill) s->cur[i] = skip(fill + 1); else if (!s->cur[i]) s->cur[i] = skip(p->s); else if (!s->once[i]) { s->cur[i] = next(s->cur[i]); if (!*s->cur[i] || *s->cur[i] == '|') { if (p->t == STB && s->step < 32) { s->once[i] = true; if (p->p != &p_parrot) sq_off(q, p->t, -1); } else s->cur[i] = skip(p->s); } }
        if (s->once[i]) continue;
        const char *k = s->cur[i], *const e = k + strcspn(k, " :"); if (*e == ':') s->wait[i] = (uint8_t)(atoi(e + 1) - 1);
        if (*k == '-') continue;
        const bool slide = *k == '~'; if (slide) k++;
        if (p->t != DRM && !slide && p->p != &p_parrot) sq_off(q, p->t, -1);
        if (*k == '.') continue;
        float vel = .78f; if (e[-1] == '!') vel = 1.f; else if (e[-1] == '?') vel = .5f;
        while (k < e) {
            if (p->t == DRM) { static const char L[] = "kschoLmrxj"; const char *f = *k == 'l' ? L + 5 : strchr(L, *k); float v = vel; if (k[1] == '!') v = 1.f; else if (k[1] == '?') v = .5f; else v = .78f; if (f) sq_on(q, DRM, 36 + (int)(f - L), v); k++; }
            else sq_on(q, p->t, name(&k) + c->tr, vel);
            while (k < e && (*k == '!' || *k == '?' || *k == ',')) k++;
        }
    }
    s->step++;
}
