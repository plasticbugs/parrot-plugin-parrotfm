// card.c -- the .syx files: 32 FM sounds in 4104 bytes, or several banks, or single sounds, one after the other
#include "card.h"
#include <string.h>
#include "app.h"
#include "cvframes.h"
#include "cvsd.h"
#include "sq.h"

#define FOLDER "/PARROTFM"
#define FILE_MAX 0x20000                // of a file, what is read: 30 banks
typedef struct { fs_t fs; fs_dir_t dir; fs_file_t e; char name[13]; bool first; int n; uint8_t *at, *end; } work_t;
_Static_assert(sizeof(work_t) <= sizeof(sq_t), "app_scratch() has no room for this");

static void got(void *arg, const uint8_t *d, int count) {
    work_t *w = arg; if (w->at + FM_BANK > w->end) return;
    memcpy(w->at, d, (size_t)count * FM_PACKED);
    for (int i = count; i < 32; i++) memcpy(w->at + i * FM_PACKED, d, FM_PACKED);     // a few single sounds: the first again in the rest
    char nm[13]; strcpy(nm, w->name); if (w->n) { size_t k = strlen(nm); if (k > 9) k = 9; nm[k++] = ' '; if (w->n > 8) nm[k++] = (char)('0' + (w->n + 1) / 10); nm[k++] = (char)('0' + (w->n + 1) % 10); nm[k] = 0; }
    if (app_bank(w->at, nm, w->n ? BANK_NEXT : w->first ? BANK_FIRST : BANK_SORT)) { w->at += FM_BANK; w->n++; }
}
static void file(work_t *w, uint8_t *buf, uint8_t *tmp) {
    const uint32_t size = w->e.size < FILE_MAX ? (uint32_t)w->e.size : FILE_MAX;
    if (size < 128 || fs_open(&w->fs, &w->e) != FS_OK) return;
    for (uint32_t k = 0; k * 512 < size; k++) { const uint32_t lba = fs_lba(&w->fs, k); if (!lba || !cvsd_read(lba, buf + k * 512)) return; }
    int n = 0; while (n < 12 && w->e.name[n]) n++;
    memcpy(w->name, w->e.name, (size_t)n); w->name[n] = 0; for (int i = 0; i < n; i++) if (w->name[i] == '.') { w->name[i] = 0; break; }
    w->n = 0; fm_syx(buf, size, tmp, got, w);
}
static bool syx(const char *t) {
    const size_t n = strlen(t); if (n < 5 || t[0] == '.') return false;                // (a Mac's ._ files)
    const char *e = t + n - 4; return e[0] == '.' && (e[1] | 32) == 's' && (e[2] | 32) == 'y' && (e[3] | 32) == 'x';
}
int card_banks(uint8_t *mem, uint32_t size, void (*idle)(void)) {
    work_t *w = app_scratch(sizeof *w); if (!w || size < FILE_MAX + 2 * FM_BANK || !cvsd_card_in()) return -1;
    memset(w, 0, sizeof *w); idle();
    if (!cvsd_resume() && !cvsd_init()) return -1;
    idle(); if (fs_mount(&w->fs, cvsd_read) != FS_OK) return -1;
    uint8_t *const buf = mem + size - FILE_MAX, *const tmp = buf - FM_BANK; w->at = mem; w->end = tmp;
    uint32_t clus = 0; const cvl_t *b = cvf_launch();
    if (b && b->path[0] && syx(b->path)) { cvsd_launched_file(b, &w->e); clus = w->e.first_clus; w->first = true; file(w, buf, tmp); w->first = false; idle(); }
    if (fs_dir_open_path(&w->fs, &w->dir, FOLDER) == FS_OK) while (fs_dir_next(&w->fs, &w->dir, &w->e) == 1)
        if (!w->e.is_dir && !(w->e.attr & FS_A_HIDDEN) && syx(w->dir.lname) && (w->e.first_clus != clus || !clus)) { file(w, buf, tmp); idle(); }
    return (int)((w->at - mem) / FM_BANK);
}

// ---- your songs ---------------------------------------------------------------------------------------------------
#define SONGS FOLDER "/SONGS"
typedef struct { fs_t fs; fs_dir_t dir; } songs_t;
static songs_t *sw;                     // (14K: in the PSRAM, card_songs()'s mem)
#define sfs (sw->fs)
#define sdir (sw->dir)
static uint8_t sec[512];
static bool mount(void) {
    if (!sw || !cvsd_card_in() || (!cvsd_resume() && !cvsd_init()) || fs_mount(&sfs, cvsd_read) != FS_OK) return false;
    fs_set_writer(&sfs, cvsd_write); return true;
}
static int to16(uint16_t *o, const char *t) { int n = 0; while (t[n] && n < 47) { o[n] = (uint8_t)t[n]; n++; } return n; }
static bool ext_is(const char *n, const char *e) {
    const size_t k = strlen(n), m = strlen(e); if (k <= m) return false;
    for (size_t i = 0; i < m; i++) if ((n[k - m + i] | 32) != (e[i] | 32)) return false;
    return true;
}
static bool stem(char *o, const char *path) {                                  // "/x/Song 2.pfm": "SONG 2"; false: longer than 16
    const char *s = strrchr(path, '/'); s = s ? s + 1 : path; int k = 0;
    while (s[k] && s[k] != '.' && k < 16) { char c = s[k]; o[k++] = c >= 'a' && c <= 'z' ? (char)(c - 32) : c; }
    o[k] = 0; return s[k] == '.' && strchr(s + k + 1, '.') == NULL;
}
static uint32_t read_into(const fs_file_t *f, uint8_t *buf, uint32_t max, void (*idle)(void)) {     // its bytes, or 0
    fs_file_t g = *f; if (!g.size || g.size > max || fs_open(&sfs, &g) != FS_OK) return 0;
    const uint32_t size = (uint32_t)g.size;
    for (uint32_t k = 0; k * 512 < size; k++) {
        const uint32_t lba = fs_lba(&sfs, k), m = size - k * 512 < 512 ? size - k * 512 : 512;
        if (!lba || !cvsd_read(lba, sec)) return 0;
        memcpy(buf + k * 512, sec, m); if (!(k & 7)) idle();
    }
    return size;
}
void card_songs(uint8_t *mem, void (*idle)(void)) {
    sw = (songs_t *)mem; if (!mount()) return;
    idle();
    fs_file_t e;
    if (fs_dir_open_path(&sfs, &sdir, SONGS) == FS_OK) while (fs_dir_next(&sfs, &sdir, &e) == 1)
        if (!e.is_dir && !(e.attr & FS_A_HIDDEN) && sdir.lname[0] != '.' && (ext_is(sdir.lname, ".pfm") || ext_is(sdir.lname, ".new"))) {
            char n[17]; if (stem(n, sdir.lname) && n[0]) app_song_file(n);    // (NAME.NEW alone: a save that was cut off)
        }
    idle();
    const cvl_t *b = cvf_launch(); uint32_t max; uint8_t *const buf = app_song_buf(&max);
    if (b && b->path[0] && ext_is(b->path, ".pfm") && buf) {
        cvsd_launched_file(b, &e); const uint32_t n = read_into(&e, buf, max, idle);
        char nm[17]; stem(nm, b->path); if (n) app_song_open(buf, n, nm);
    }
}
static int write_file(const uint16_t *nm, int n, const uint8_t *d, uint32_t size, void (*idle)(void)) {
    fs_file_t f; bool made; const int e = fs_create(&sfs, SONGS, nm, n, size, &f, &made);
    if (e == FS_EFULL) return APP_FULL;
    if (e != FS_OK || !made || fs_open(&sfs, &f) != FS_OK) return APP_REFUSED;
    for (uint32_t k = 0; k * 512 < size; k++) {
        const uint32_t m = size - k * 512 < 512 ? size - k * 512 : 512;
        memset(sec, 0, 512); memcpy(sec, d + k * 512, m);
        if (fs_write_sec(&sfs, k, sec) != FS_OK) return APP_REFUSED;
        if (!(k & 7)) idle();
    }
    for (uint32_t k = 0; k * 512 < size; k++) {                                 // and read back
        const uint32_t lba = fs_lba(&sfs, k), m = size - k * 512 < 512 ? size - k * 512 : 512;
        if (!lba || !cvsd_read(lba, sec) || memcmp(sec, d + k * 512, m)) return APP_CHECK;
        if (!(k & 7)) idle();
    }
    return 0;
}
int card_job(const app_job_t *j, void (*idle)(void)) {
    if (!mount()) return APP_NO_CARD;                                           // (again each time: the card may be another)
    idle();
    if (j->kind == APP_JOB_LOAD) {
        char path[48] = SONGS "/"; strcat(path, j->name); fs_file_t f;
        if (fs_find(&sfs, path, &f) != FS_OK || f.is_dir) return APP_GONE;
        return (int)read_into(&f, j->buf, j->max, idle);
    }
    fs_file_t dir; bool made; uint16_t nm[48], spare[48]; int n = to16(nm, "PARROTFM"), e;
    if ((e = fs_mkdir(&sfs, "/", nm, n, &dir, &made)) != FS_OK) return e == FS_EFULL ? APP_FULL : APP_REFUSED;
    n = to16(nm, "SONGS"); if ((e = fs_mkdir(&sfs, FOLDER, nm, n, &dir, &made)) != FS_OK) return e == FS_EFULL ? APP_FULL : APP_REFUSED;
    char t[32]; strcpy(t, j->name); char *dot = strrchr(t, '.'); if (!dot) return APP_REFUSED;
    strcpy(dot, ".NEW"); const int ns = to16(spare, t), nf = to16(nm, j->name);
    fs_delete(&sfs, SONGS, spare, ns);
    int r = write_file(spare, ns, j->data, j->size, idle); if (r) return r;
    e = fs_delete(&sfs, SONGS, nm, nf); if (e != FS_OK && e != FS_ENOFILE) return APP_REFUSED;
    r = write_file(nm, nf, j->data, j->size, idle); if (r) return r;
    fs_delete(&sfs, SONGS, spare, ns);
    return 0;
}
