// card.h -- the sound banks on the card
#pragma once
#include <stdint.h>
// The banks of the file the menu started the plugin with, then of every .syx file in /PARROTFM, into app_bank(). mem: room for
// them, of which some is only used while it reads. It takes the card's start and a few ms a file: at the plugin's start,
// before app_tune() (it works in app_scratch()). idle: called now and then. How many banks; -1: no card.
int card_banks(uint8_t *mem, uint32_t size, void (*idle)(void));
// Your songs, in /PARROTFM/SONGS: their names to app_song_file(), and the song the menu started the plugin with (a
// .pfm) to app_song_open(). At the start, after card_banks(). mem: CARD_SONGS_MEM bytes it keeps (the PSRAM).
#define CARD_SONGS_MEM 16384
void card_songs(uint8_t *mem, void (*idle)(void));
// A save or a load app_job() gave: app_job_done()'s result. A save writes NAME.NEW and reads it back, then NAME.PFM the
// same, then deletes NAME.NEW: cut off anywhere, one of the two is whole.
#include "app.h"
int card_job(const app_job_t *j, void (*idle)(void));
