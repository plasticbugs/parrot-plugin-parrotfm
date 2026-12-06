// render.c SCRIPT SECONDS OUT.lists -- the app's lists for a script of inputs, for tools/parrotfm/play.lua in MAME
// (its chip's ideal 2 dB steps, its 179 T a sample). SCRIPT: "ms:thing=value ...", things joy1 joy2 (u d l r a b),
// key1 key2 (0-9 * #, or - to let go), dj (-1 to 1), midi (hex bytes, joined by +), usb (asking, computer
// or hub: what the port did, app_usb). Also OUT.f32 nothing: MAME records.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "fm6.h"
void app_song_say(void);
static int16_t mem[140000];
static uint8_t songmem[APP_MEM];
static void job(void) {                         // a save or a load: NAME in the folder $SONGS
    const app_job_t *j = app_job(); if (!j) return;
    const char *dir = getenv("SONGS"); char path[512]; snprintf(path, sizeof path, "%s/%s", dir ? dir : ".", j->name);
    int r;
    if (j->kind == APP_JOB_SAVE) { FILE *f = fopen(path, "wb"); r = f && fwrite(j->data, 1, j->size, f) == j->size ? 0 : APP_REFUSED; if (f) fclose(f); }
    else { FILE *f = fopen(path, "rb"); r = f ? (int)fread(j->buf, 1, j->max, f) : APP_GONE; if (f) fclose(f); }
    printf("job %s %s: %d\n", j->kind == APP_JOB_SAVE ? "save" : "load", j->name, r); app_job_done(r);
}
static char name[13];
static void got(void *a, const uint8_t *d, int n) { (void)a; uint8_t *m = calloc(1, FM_BANK); memcpy(m, d, (size_t)n * FM_PACKED); app_bank(m, name, BANK_SORT); }
static void banks(char *files) {                // BANKS="a.syx b.syx": as if they were on the card
    for (char *t = strtok(files, " "); t; t = strtok(NULL, " ")) {
        static uint8_t b[131072], tmp[FM_BANK]; FILE *f = fopen(t, "rb"); if (!f) { perror(t); exit(1); } const size_t n = fread(b, 1, sizeof b, f); fclose(f);
        const char *s = strrchr(t, '/'); snprintf(name, sizeof name, "%s", s ? s + 1 : t); name[strcspn(name, ".")] = 0; fm_syx(b, n, tmp, got, NULL);
    }
}
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    const float per = argc > 4 ? (float)atof(argv[4]) : 179.2f; const double ms = APP_N * per / 3579.545;
    float ladder[3][16]; for (int c = 0; c < 3; c++) for (int i = 0; i < 16; i++) ladder[c][i] = i == 15 ? 0 : powf(10.f, -.1f * (float)i);
    if (getenv("BANKS")) banks(strdup(getenv("BANKS")));
    if (getenv("SONG_FILES")) { char *s = strdup(getenv("SONG_FILES")); for (char *k = strtok(s, " "); k; k = strtok(NULL, " ")) app_song_file(k); }
    app_start(mem, songmem); app_in_t in = {0, 0, -1, -1, 0}; const char *p = argv[1]; FILE *f = fopen(argv[3], "wb"); if (!f) return 1;
    const int n = (int)(atof(argv[2]) * 1000 / ms);
    for (int i = 0; i < n; i++) {
        const double t = i * ms; uint8_t l[APP_LIST];
        if (i == 100) app_tune(per, ladder);
        while (*p) {
            char *e; const double at = strtod(p, &e); if (at > t) break;
            char w[64]; int k = 0; for (e++; *e && *e != ' ' && k < 63; ) w[k++] = *e++; w[k] = 0; while (*e == ' ') e++; p = e;
            char *v = strchr(w, '='); if (!v) return 3; *v++ = 0;
            if (!strncmp(w, "joy", 3)) { uint8_t b = 0; for (; *v; v++) b |= (uint8_t)(1 << (strchr("urdlab", *v) - "urdlab")); *(w[3] == '2' ? &in.held2 : &in.held1) = b; }
            else if (!strncmp(w, "key", 3)) { const int8_t c = *v == '-' ? -1 : *v == '*' ? 10 : *v == '#' ? 11 : (int8_t)(*v - '0'); *(w[3] == '2' ? &in.key2 : &in.key1) = c; }
            else if (!strcmp(w, "dj")) in.dj = (float)atof(v);
            else if (!strcmp(w, "pad")) in.extra = (uint8_t)atoi(v);
            else if (!strcmp(w, "usb")) app_usb(!strcmp(v, "asking") ? APP_USB_ASKING : !strcmp(v, "computer") ? APP_USB_COMPUTER : APP_USB_HUB);
            else if (!strcmp(w, "midi")) { uint8_t m[3]; int c = 0; for (char *q = v; c < 3 && *q; q += *q == '+') m[c++] = (uint8_t)strtol(q, &q, 16); app_midi(m, c); }
            else return 4;
        }
        app_list(&in, l); fwrite(l, 1, sizeof l, f); job();
    }
    fclose(f); printf("%d lists, %.1f s\n", n, n * ms / 1000); app_song_say(); return 0;
}
