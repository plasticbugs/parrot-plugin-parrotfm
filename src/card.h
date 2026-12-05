// card.h -- the sound banks on the card
#pragma once
#include <stdint.h>
// The banks of the file the menu started the plugin with, then of every .syx file in /PARROTFM, into app_bank(). mem: room for
// them, of which some is only used while it reads. It takes the card's start and a few ms a file: at the plugin's start,
// before app_tune() (it works in app_scratch()). idle: called now and then. How many banks; -1: no card.
int card_banks(uint8_t *mem, uint32_t size, void (*idle)(void));
