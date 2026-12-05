// the app's work for each list, for tools/armcount: the song, and chords and drums played over it as fast as it goes
#include <math.h>
#include "app.h"
#include "benchclock.h"
#include "cvpsram.h"
#include "ladder.h"
void __attribute__((noinline)) bench_mark(void) { __asm volatile("" ::: "memory"); }
#ifndef SONG
#define SONG 1                          // presses left fire: 1 is the song, 2 the FM one, 3 the Christmas one
#endif
#ifdef MORE
#include "more_banks.h"                  // more banks, from a folder on the include path: static const uint8_t more_banks[N][4096]
#endif
#ifndef PICK
#define PICK 3                          // presses right: 3 is the pad, 4 voices a press
#endif
// MINE: your song instead, recorded from list 45 on (controller 2's left fire), round and round, what's played going on
// top; with STEP, a new sound each STEP lists, so a new track (7 at most, then the same ones again)
int main(void) {
#ifdef MORE
    for (unsigned i = 0; i < sizeof more_banks / 4096; i++) app_bank(more_banks[i], "MORE", i ? BANK_NEXT : BANK_FIRST);
#endif
    app_start((int16_t *)CVPSRAM_CACHED, (uint8_t *)CVPSRAM_CACHED + 0x100000); app_tune(182.f, ladder);    // (main.c's places)
    static uint8_t list[APP_LIST]; app_in_t in = {0, 0, -1, -1, 0, 0};
#ifdef FM
    for (int i = 0; i < 70; i++) { in.held1 = i < 60 ? 16 : 0; app_list(&in, list); }                   // the list of sounds
    for (int i = 0; i < 4 * FM; i++) { in.held1 = i % 4 == 1 ? 2 : 0; app_list(&in, list); }
    for (int i = 0; i < 8; i++) { in.held1 = i == 1 ? 32 : i == 5 ? 16 : 0; app_list(&in, list); }      // chords, and back
#endif
    for (uint32_t i = 0;; i++) {
        // the sound (FM=1, 2: that bank's, PICK of them on from its first, with chords), then the song
#ifdef MINE
        in.held1 = i < 40 ? (i % 4 < 2 && i / 4 < PICK ? 2 : 0) : 0; in.held2 = i == 45 ? 16 : 0;
#else
        in.held1 = i < 40 ? (i % 4 < 2 && i / 4 < PICK ? 2 : 0) : i >= 45 && i < 45 + 4 * SONG && (i - 45) % 4 < 2 ? 16 : 0;
#endif
        if (i > 60) { in.key1 = i / 30 % 4 == 3 ? -1 : (int8_t)(1 + i / 30 % 9); in.key2 = i / 12 % 2 ? (int8_t)(1 + i / 24 % 9) : -1; if (i % 1500 > 1200) in.dj = -.7f; else in.dj = 0; if (i % 2000 > 1800) in.held1 |= 32; }
#ifdef STEP
        if (i > 60 && i % STEP < 2) in.held1 |= 2;                              // on to the next sound, every STEP lists, with a key down
#endif
        app_list(&in, list); bench_mark();
    }
}
extern uint32_t __stack_top;
void __attribute__((naked, noreturn)) _start(void) { __asm volatile("ldr sp, =__stack_top\n bl main\n b ."); }
void *_sbrk(int n) { (void)n; return (void *)-1; }
