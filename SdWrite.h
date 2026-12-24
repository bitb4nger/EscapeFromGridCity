// CHSd's card driver, plus the one thing it lacks: writing a block. Its two
// .cpp files are compiled here under other names (cardsd, cardfat), so that
// sdWrite() can use the driver's own command code instead of a second copy (the
// library's copies are then unused, and the linker drops them). For
// CardScan.cpp only.
#pragma once
#include <Arduino.h>
#include <string.h>

#if defined(CHSIM)
#include <SdSpi.h>
#define fat cardfat
#include <Fat.cpp>
#include <stdio.h>
#include <stdlib.h>
static bool sdWrite(uint32_t lba, const uint8_t *src) {     // the simulator's card is an image file
    const char *path = getenv("CHSD_CARD");
    FILE *f = path ? fopen(path, "r+b") : nullptr;
    if (!f) return false;
    bool ok = !fseek(f, (long)lba * 512, SEEK_SET) && fwrite(src, 1, 512, f) == 512;
    return !fclose(f) && ok;
}
#else
#define sd cardsd
#define fat cardfat
#include <SdSpi.cpp>
#include <Fat.cpp>

namespace sd {
// Overwrites the block at lba, on a card init() has brought up. Call it where
// read() may be called; the caller must have checked what is there first.
static bool write(uint32_t lba, const uint8_t *src) {
    claim();
    bool ok = wait(false) == 0xFF && cmd(24, hc ? lba : lba << 9) == 0;
    if (ok) {
        xfer(0xFF);
        xfer(0xFE);
        for (uint32_t i = 0; i < 512; i++) xfer(src[i]);
        xfer(0xFF);                                         // the CRC16, unchecked
        xfer(0xFF);
        ok = (xfer(0xFF) & 0x1F) == 5 && wait(false) == 0xFF;   // accepted, then programmed
    }
    release();
    return ok;
}
}  // namespace sd
static bool sdWrite(uint32_t lba, const uint8_t *src) { return sd::write(lba, src); }
#endif

// A file's first block on the card: all this game reads of any file. (0: an
// empty file, or a bad entry.)
namespace fat {
static uint32_t firstBlock(const File &f) {
    return f.cluster < 2 || f.cluster >= v.end ? 0 : v.data + ((f.cluster - 2) << v.shift);
}
}  // namespace fat
