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
    if (b && b->path[0]) { cvsd_launched_file(b, &w->e); clus = w->e.first_clus; w->first = true; file(w, buf, tmp); w->first = false; idle(); }
    if (fs_dir_open_path(&w->fs, &w->dir, FOLDER) == FS_OK) while (fs_dir_next(&w->fs, &w->dir, &w->e) == 1)
        if (!w->e.is_dir && !(w->e.attr & FS_A_HIDDEN) && syx(w->dir.lname) && (w->e.first_clus != clus || !clus)) { file(w, buf, tmp); idle(); }
    return (int)((w->at - mem) / FM_BANK);
}
