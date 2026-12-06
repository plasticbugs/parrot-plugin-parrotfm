// cart.c -- main.c's loop against a stand-in console that takes a list every PER Z80 cycles a sample: does it find the
// sample rate, keep the lists coming, count a stall, and leave the right note? (cc ... -DPER=182.04 -DSTALL_AT=...)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
void app_banks_say(void); void app_song_say(void);
#define main plugin_main
#include "../src/main.c"
#undef main
#ifndef PER
#define PER 182.04
#endif
#ifndef SECONDS
#define SECONDS 20
#endif
static double now; static uint32_t frames; static int ready; static double next = 300000; static uint32_t pubs, again, bad; static char note[40]; static uint8_t mem[1 << 21];
static void run(void) { while (now >= next) { next += 128 * PER / 3.579545; frames++; if (ready) ready = 0; else again++; } }
uint32_t time_us_32(void) { now += 3; run(); return (uint32_t)now; }
void cvf_start(const cvf_config_t *c) { if (c->kernel[0] != 0x55 || c->kernel_len != 16384) exit(9); }
void cvf_task(uint32_t t) { (void)t; if (now > SECONDS * 1e6) { app_banks_say(); app_song_say(); printf("%u lists started, %u published, %u played again in all; note \"%s\"; %u bad lists\n", frames, pubs, again, note, bad); exit(0); } }
void cvf_note(const char *s) { strcpy(note, s); if (strlen(s) > 32) exit(8); }
uint32_t cvf_frames(void) { return frames; }
bool cvf_waiting(void) { return ready; }
// $INPUT: "seconds:thing=value ..." as render.c's (joy1 joy2: u r d l a b; key1 key2: 0-9 * # or -), else a press of
// controller 1's left fire at 5 s
static uint8_t held_[2], key_[2] = {15, 15}; static const char *inp;
static void usb_in(const char *w, const char *v);
static void input(void) {
    if (!inp) { inp = getenv("INPUT"); if (!inp) inp = "5:joy1=a 5.1:joy1="; }
    while (*inp) {
        char *e; const double at = strtod(inp, &e); if (at * 1e6 > now) break;
        char w[64]; int k = 0; for (e++; *e && *e != ' ' && k < 63; ) w[k++] = *e++; w[k] = 0; while (*e == ' ') e++; inp = e;
        char *v = strchr(w, '='); if (!v) exit(5); *v++ = 0; const int c = w[3] == '2';
        if (!strncmp(w, "joy", 3)) { uint8_t b = 0; for (; *v; v++) b |= (uint8_t)(1 << (strchr("urdlab", *v) - "urdlab")); held_[c] = b; }
        else if (!strncmp(w, "key", 3)) { static const char *const keys = "0123456789*#"; static const uint8_t raw[12] = {10, 13, 7, 12, 2, 3, 14, 5, 1, 11, 9, 6}; key_[c] = *v == '-' ? 15 : raw[strchr(keys, *v) - keys]; }
        else if (!strcmp(w, "usb") || !strcmp(w, "midi")) usb_in(w, v);
        else exit(6);
    }
}
void cvf_input(uint8_t *j, uint8_t *f, uint8_t *k) { input(); *j = (uint8_t)(~held_[0] & 15); *f = (uint8_t)((held_[0] & 16 ? 0 : 1) | (held_[0] & 32 ? 0 : 2)); *k = key_[0]; }
void cvf_input2(uint8_t *j, uint8_t *f, uint8_t *k) { input(); *j = (uint8_t)(~held_[1] & 15); *f = (uint8_t)((held_[1] & 16 ? 0 : 1) | (held_[1] & 32 ? 0 : 2)); *k = key_[1]; }
bool cvf_publish(const uint8_t *l, size_t n) {
    if (ready) return false;
    ready = 1; pubs++; if (n != APP_LIST) bad++;
    for (int i = 0; i < APP_N; i++) { const uint8_t *w = l + (i < APP_FREE ? i * 5 : APP_FREE * 5 + (i - APP_FREE) * 3); const bool ok = (w[0] >> 4 == 9 || w[0] == 0) && w[1] >> 4 == 11 && w[2] >> 4 == 13; if (!ok) { bad++; break; } if (i < APP_FREE && w[3] && w[3] != 0xBE && w[3] != 0xBF && w[3] != 0xFF) { bad++; break; } }
    now += pubs < 80 ? 600 : 4300; run();          // the next list's work
#ifdef STALL_AT
    if (now > STALL_AT * 1e6 && now < STALL_AT * 1e6 + 7000) now += 30000;
#endif
    run(); return true;
}
void cvd_start(void) {} void cvd_stage(uint32_t n) { (void)n; }
bool cvpsram_init(void) { return true; }
// the USB port: input's usb=asking|computer|hub (else a device looking for a computer), and midi= (hex bytes joined
// by +) as a computer's or a keyboard's
static cvusb_mode_t umode = CVUSB_WAITING; static uint8_t mq[64][4]; static int mq_in, mq_out;
void cvusb_start(void) {} void cvusb_task(void) {} cvusb_mode_t cvusb_mode(void) { return umode; }
int cvusb_midi_read(uint8_t m[3]) { if (mq_out == mq_in) return 0; memcpy(m, mq[mq_out], 3); const int n = mq[mq_out][3]; mq_out = (mq_out + 1) % 64; return n; }
static void usb_in(const char *w, const char *v) {
    if (!strcmp(w, "usb")) { umode = !strcmp(v, "asking") ? CVUSB_ASKING : !strcmp(v, "computer") ? CVUSB_DEVICE : !strcmp(v, "hub") ? CVUSB_HOST : (exit(6), CVUSB_NONE); return; }
    if (umode != CVUSB_DEVICE && umode != CVUSB_HOST) return;                 // (nothing comes in while it's looking)
    int c = 0; uint8_t *m = mq[mq_in]; for (char *q = (char *)v; c < 3 && *q; q += *q == '+') m[c++] = (uint8_t)strtol(q, &q, 16);
    m[3] = (uint8_t)c; mq_in = (mq_in + 1) % 64;
}
bool cvusb_pad(int n, gamepad_t *p) { (void)n; (void)p; return false; } uint32_t cvusb_pad_dirs(const gamepad_t *p) { (void)p; return 0; }
uint8_t *psram_at(void) { return mem; }
// the card: the image in $CARD, and the file the menu started the plugin with ($OPEN, a path on it)
#include "cvsd.h"
static FILE *img;
bool cvsd_card_in(void) { const char *p = getenv("CARD"); if (p && *p && !img) img = fopen(p, "r+b"); return img != NULL; }
bool cvsd_write(uint32_t lba, const uint8_t *b) { now += 900; run(); return !fseek(img, (long)lba * 512, SEEK_SET) && fwrite(b, 512, 1, img) == 1 && !fflush(img); }
bool cvsd_resume(void) { return false; }
bool cvsd_init(void) { now += 300000; run(); return true; }
bool cvsd_read(uint32_t lba, uint8_t *b) { now += 220; run(); return !fseek(img, (long)lba * 512, SEEK_SET) && fread(b, 512, 1, img) == 1; }
const cvl_t *cvf_launch(void) {
    static cvl_t b; const char *p = getenv("OPEN"); if (!p || !*p) return NULL;
    static fs_t fs; fs_file_t f; if (fs_mount(&fs, cvsd_read) != FS_OK || fs_find(&fs, p, &f) != FS_OK) exit(7);
    strcpy(b.path, p); b.file_size = f.size; b.file_clus = f.first_clus; b.file_contig = f.contig; return &b;
}
int main(void) { return plugin_main(); }
