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
} app_in_t;

void app_start(int16_t *samples);                       // the picture; samples: room for 270K (the PSRAM), or NULL
void app_tune(float per_t, const float ladder[3][16]);  // the sound: the console's own sample period and volumes
void app_list(const app_in_t *in, uint8_t list[APP_LIST]);
void app_midi(const uint8_t *m, int n);
// a bank of 32 FM sounds (fm6.h's 4096 bytes, which stay where they are): the one to start with (before any other), in
// its place among the others by name, or the next of the same file
enum { BANK_FIRST, BANK_SORT, BANK_NEXT };
bool app_bank(const uint8_t *sounds, const char *name, int where);
void *app_scratch(size_t n);                            // memory the sound only needs from app_tune() on
void app_note(int which, float value);                  // for the bottom line: 0 late lists, 1 Z80 cycles a sample
