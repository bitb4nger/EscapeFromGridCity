// The SD card's game list and the save on it (see CardScan.h). Every call uses
// SPI1, which the panel shares: only between gfx_wait() and the next flush.

#include <Arduino.h>
#include <CHGfx.h>
#include <SdSpi.h>
#include <Fat.h>
#include <string.h>
#include "CardScan.h"
#include "SdWrite.h"

static const uint8_t MAX_TITLES = 8;
static char titles[MAX_TITLES][20];
static uint8_t nTitles;
static uint8_t *buf;                     // gfx_chunkScratch(): idle before the first flush
static uint8_t blk[512] __attribute__((aligned(4)));
static fat::File sub[4];                 // folders under GAMES/, looked in next
static uint8_t nSub;
static uint32_t saveLba;                 // the save file's block on the card, or 0

// A CHG file's header holds its title at 0x20 (spec/chg.md).
static bool onEntry(const char *name, const fat::File &f, bool isDir, void *) {
    if (nTitles >= MAX_TITLES) return false;
    if (isDir) { if (nSub < 4 && name[0] != '.') sub[nSub++] = f; return true; }
    if (memcmp(name + 8, "CHG", 3)) return true;
    fat::Run r[1];
    if (fat::runs(f, r, 1, blk) < 0 && fat::runs(f, r, 1, blk) != fat::E_FRAG) return true;
    if (!fat::read(r, 1, 0, blk)) return true;
    char *t = titles[nTitles];
    memcpy(t, blk + 0x20, 19);
    t[19] = 0;
    for (int i = 0; t[i]; i++) if (t[i] >= 'a' && t[i] <= 'z') t[i] -= 32;
    if (!t[0] || !strncmp(t, "ESCAPE FROM GRID", 16)) return true;   // not this game
    for (uint8_t i = 0; i < nTitles; i++) if (!memcmp(titles[i], t, 20)) return true;   // (zero-padded: memcmp, no strcmp)
    nTitles++;
    return true;
}

uint8_t cardScan() {
    nTitles = 0; nSub = 0;
    buf = gfx_chunkScratch();
    if (fat::mount(buf) < 0) return 0;
    fat::File games;
    fat::Run r[1];
    if (!fat::find("GRIDCITYSAV", games, buf) && fat::runs(games, r, 1, buf) == 1) saveLba = r[0].lba;
    if (fat::folder("GAMES      ", games, buf) < 0) return 0;
    fat::list(games, onEntry, nullptr, buf);
    uint8_t n = nSub;
    nSub = 4;                            // no deeper than one level
    for (uint8_t i = 0; i < n; i++) fat::list(sub[i], onEntry, nullptr, buf);
    return nTitles;
}

uint8_t cardCount() { return nTitles; }
const char *cardTitle(uint8_t i) { return i < nTitles ? titles[i] : ""; }

// The save file is one block: "EGCYSAV3", then the data. Its place on the card
// was found at start-up, so the block is read and its name checked before every
// write: a card swapped since then is never written to.
static const char SAVE_NAME[] = "EGCYSAV3";

static bool saveBlock() {
    return saveLba && sd::read(saveLba, blk) && !memcmp(blk, SAVE_NAME, 8);
}

bool cardLoad(void *data, uint16_t size) {
    if (!saveBlock()) { saveLba = 0; return false; }
    memcpy(data, blk + 8, size);
    return true;
}

bool cardStore(const void *data, uint16_t size) {
    if (saveBlock()) {
        memcpy(blk + 8, data, size);
        if (sdWrite(saveLba, blk) && saveBlock() && !memcmp(blk + 8, data, size)) return true;
    }
    saveLba = 0;                         // gone or failing: not again until the next start
    return false;
}

bool cardSaves() { return saveLba != 0; }
