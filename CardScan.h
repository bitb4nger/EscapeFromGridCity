#pragma once
#include <stdint.h>

// The SD card: the titles of the other games on it (GAMES/*.CHG, and one
// level of folders), read once at start-up for someone who likes to read
// your mind. No card, or no FAT volume on it: no titles.
uint8_t cardScan();                      // returns how many titles it found
uint8_t cardCount();
const char *cardTitle(uint8_t i);        // 0 .. cardCount()-1, capitals, at most 19 characters

// The save, in GRIDCITY.SAV in the card's root folder. The game can't make the
// file, only write in it: copy it to the card once. Call after cardScan(),
// between gfx_wait() and the next flush.
bool cardLoad(void *data, uint16_t size);         // false: no save file on the card
bool cardStore(const void *data, uint16_t size);  // false: not written (then cardSaves() turns false)
bool cardSaves();
bool cardFound();                        // there is a card, and its files can be read
