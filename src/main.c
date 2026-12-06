// Parrot FM: the cart's side. The instrument is app.c (the engine sq.c, the
// volumes dac.c, the music song.c); the console runs kernel/synthkernel.asm.
#include <math.h>
#include <string.h>

#include "pico/stdlib.h"

#include "app.h"
#include "card.h"
#include "cvdiag.h"
#include "cvframes.h"
#include "cvinput.h"
#include "cvpsram.h"
#include "cvusb.h"
#include "handoff.h"
#include "ladder.h"
#include "synthkernel.h"

#define Z80_MHZ 3.579545f
static uint8_t list[APP_LIST];

static void leave_note(uint32_t late, float per) {          // the menu's bottom line after RESET
    char t[33] = "PARROT FM LATE "; int n = 15; char d[12]; int k = 0;
    do d[k++] = (char)('0' + late % 10); while (late /= 10);
    while (k) t[n++] = d[--k];
    t[n++] = ' '; uint32_t v = (uint32_t)(per * 100.f + .5f);
    do d[k++] = (char)('0' + v % 10); while (v /= 10);
    while (k) { t[n++] = d[--k]; if (k == 2) t[n++] = '.'; }
    t[n++] = 'T'; t[n] = 0; cvf_note(t);
}

static void idle(void) { cvf_task(time_us_32()); }

int main(void) {
    static const cvf_config_t cfg = {synthkernel_bin, SYNTHKERNEL_BIN_LEN, handoff_bin, HANDOFF_BIN_LEN};
    cvf_start(&cfg);
    app_in_t in = {0, 0, -1, -1, 0, 0};
    // Before the console can start the kernel: an empty list is zeros, and the sound chip would take those as noise.
    for (int i = 0; i < APP_N; i++) {
        uint8_t *w = list + (i < APP_FREE ? i * 5 : APP_FREE * 5 + (i - APP_FREE) * 3);
        w[0] = 0x9F; w[1] = 0xBF; w[2] = 0xDF;
    }
    cvf_publish(list, sizeof list);
    cvd_start();
    cvf_note("PARROT FM");
    cvd_stage(1);
    const bool ram = cvpsram_init();
    app_start(ram ? (int16_t *)CVPSRAM_CACHED : NULL, ram ? (uint8_t *)CVPSRAM_CACHED + 0x100000 : NULL);     // (songs past the banks)
    idle();
    if (ram) card_banks((uint8_t *)CVPSRAM_CACHED + 0x80000, 0x80000, idle);        // (past the samples' 270K)
    idle();
    if (ram) card_songs((uint8_t *)CVPSRAM_CACHED + 0x1C0000, idle);          // (past the songs' REC_MEM)
    idle();
    cvd_stage(2);
    cvusb_start();

    static cvin_t ci; cvin_init(&ci);
    // The port is a MIDI device for 1.5 s: a computer on it takes it (Parrot FM is its MIDI port, and what comes in
    // plays as a keyboard's would), or the cart is the host of a hub's pads and keyboards (cvusb.c).
    cvusb_mode_t usb_was = CVUSB_NONE;
    bool pending = false, tuned = false, based = false;
    uint32_t made = 1, seen = 0, late = 0, t0 = 0, f0 = 0, base = 0, tpoll = 0, tunedf = 0;
    float per = 0;
    for (;;) {
        const uint32_t t = time_us_32();
        cvf_task(t);
        cvusb_task();
        const cvusb_mode_t um = cvusb_mode();
        if (um != usb_was) {
            usb_was = um;
            if (um == CVUSB_ASKING) app_usb(APP_USB_ASKING);
            else if (um == CVUSB_DEVICE) app_usb(APP_USB_COMPUTER);
            else if (um == CVUSB_HOST) app_usb(APP_USB_HUB);
        }
        uint8_t m[3]; int n;
        while ((n = cvusb_midi_read(m)) > 0) app_midi(m, n);
        const uint32_t f = cvf_frames(), tf = time_us_32();
        // The console's own sample rate, from how long its lists take: 64 of them or more, 8 after the first. Only a
        // start seen at once counts: one that came while this loop was busy is up to 0.5 ms old.
        const bool at_once = tf - tpoll < 60; tpoll = tf;
        if (f != seen && !tuned && at_once) {
            if (f >= 8 && !f0) { f0 = f; t0 = tf; }
            else if (f0 && f - f0 >= 64) {
                per = (float)(tf - t0) * Z80_MHZ / (float)((f - f0) * APP_N);
                if (!(per > 170.f && per < 200.f)) per = APP_PER_T;
                app_tune(per, ladder); tuned = true; tunedf = f;
                cvd_stage(3);
            }
        }
        if (pending && cvf_publish(list, sizeof list)) { pending = false; made++; }
        // Late: the console had no new list and ran the last one again (a list started that wasn't taken).
        if (f != seen && tuned && f > tunedf + 16) {
            const bool waiting = cvf_waiting();
            if (f == cvf_frames()) {
                const uint32_t again = f - (made - waiting);
                if (!based) { based = true; base = again; }
                else if ((int32_t)(again - base) > (int32_t)late) { late = again - base; }
            }
            if (!(f & 127)) leave_note(late, per);
        }
        seen = f;
        if (pending) continue;
        // a save or a load, once the console has had a list of silence: it plays it again while the card works
        const app_job_t *j = app_job();
        if (j) { app_job_done(card_job(j, idle)); based = false; continue; }
        uint8_t joy, fire, key;
        cvf_input(&joy, &fire, &key); cvin_frame(&ci, joy, fire, key); cvin_update(&ci);
        in.held1 = ci.held; in.key1 = ci.key;
        cvf_input2(&joy, &fire, &key);
        in.held2 = (uint8_t)((~joy & 15) | (fire & 1 ? 0 : CVIN_FIRE_L) | (fire & 2 ? 0 : CVIN_FIRE_R));
        in.key2 = (int8_t)cvin_decode_key(key);
        gamepad_t g; const bool gp = cvusb_pad(0, &g);
        in.dj = gp && (g.ry > 300 || g.ry < -300) ? (float)g.ry / GP_STICK_MAX : 0;
        in.extra = (uint8_t)(gp ? (g.buttons & GP_L ? 1 : 0) | (g.buttons & GP_R ? 2 : 0) : 0);
        app_list(&in, list);
        pending = true;
    }
}
