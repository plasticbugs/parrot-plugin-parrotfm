// app.h -- the instrument without the cart: what is played in, a list for the
// console out. main.c runs it on the cart, test/render.c on a computer.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// the list synthkernel.asm plays: 105 packets of 5 bytes, 23 of 3
#define APP_N       128                 // samples a list
#define APP_FREE    105                 // packets with a free port write
#define APP_LIST    (APP_FREE * 5 + (APP_N - APP_FREE) * 3)
#define APP_GAP_T   47                  // a volume write to the next (Z80 cycles)
#define APP_PER_T   182                 // a sample to the next, as counted: the cart measures it

typedef struct {
    uint8_t held1, held2;               // CVIN_* bits, 1 = down
    int8_t key1, key2;                  // 0-9, 10 *, 11 #, -1 none
    float dj;                           // a pad's stick, -1 to 1 (0: none)
    uint8_t extra;                      // a pad's L (1) and R (2): RECORD and PLAY, as controller 2's fires
} app_in_t;

#define APP_MEM 0x70000                 // app_start's mem: songs (rec.h's REC_MEM), and the repeat's last 8192 samples
void app_start(int16_t *samples, uint8_t *mem);         // the picture; samples: room for 270K, mem: APP_MEM (both the PSRAM), or NULL
void app_tune(float per_t, const float ladder[3][16]);  // the sound: the console's own sample period and volumes
void app_list(const app_in_t *in, uint8_t list[APP_LIST]);
void app_midi(const uint8_t *m, int n);
// The USB port, when it changes: a computer asking its user to allow the cart, the cart a MIDI port on a computer,
// or the hub's pads and keyboards (after the computer was asked and wasn't allowed). It says so on the screen.
enum { APP_USB_ASKING = 1, APP_USB_COMPUTER, APP_USB_HUB };
void app_usb(int state);
// a bank of 32 FM sounds (fm6.h's 4096 bytes, which stay where they are): the one to start with (before any other), in
// its place among the others by name, or the next of the same file
enum { BANK_FIRST, BANK_SORT, BANK_NEXT };
bool app_bank(const uint8_t *sounds, const char *name, int where);
void *app_scratch(size_t n);                            // memory the sound only needs from app_tune() on

// Your song on the card. At the start: the songs there (app_song_file, NAME without .pfm), and the one the menu
// opened (app_song_open). Then, a save or a load: app_job() gives it once the console's sound is quiet (it says so on
// the screen first), main.c does it, and app_job_done() takes the result: >= 0 done (a load: the bytes read into
// buf), < 0 one of these.
enum { APP_JOB_SAVE = 1, APP_JOB_LOAD };
enum { APP_NO_CARD = -1, APP_FULL = -2, APP_GONE = -3, APP_CHECK = -4, APP_REFUSED = -5 };
typedef struct {
    int kind;
    char name[24];                      // "SONG1.PFM": in /PARROTFM/SONGS
    const uint8_t *data; uint32_t size; // to save
    uint8_t *buf; uint32_t max;         // to load into
} app_job_t;
const app_job_t *app_job(void);
void app_job_done(int result);
void app_song_file(const char *name);
bool app_song_open(const uint8_t *d, uint32_t n, const char *name);
uint8_t *app_song_buf(uint32_t *max);
