// One 512-byte block written to the SD card. CHSd only reads, so this is the
// missing half, for CardScan.cpp's save block. Call it where sd::read() may be
// called (after gfx_wait(), before the next flush), on a card sd::init() has
// brought up. It overwrites whatever is at that block: the caller must have
// checked what is there first.
#pragma once
#include <stdint.h>
#include <string.h>

#if defined(CHSIM)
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
#if defined(ARDUINO_CHGAME_REV1)
static const uint32_t SD_CS = 1u << 3;                     // PB3 (Rev0: PB11), as in CHSd
#else
static const uint32_t SD_CS = 1u << 11;
#endif

static uint8_t sdByte(uint8_t b) {
    SPI1->DATAR = b;
    while (!(SPI1->STATR & 1)) {}
    return (uint8_t)SPI1->DATAR;
}

static void sdSpi(uint16_t ctlr1) {                        // the clock may change only while SPI is off
    while (SPI1->STATR & 0x80) {}
    SPI1->CTLR1 = (uint16_t)(ctlr1 & ~0x40);
    SPI1->CTLR1 = ctlr1;
}

static bool sdReady() {                                    // the card lets go of the line within 1 s
    uint32_t t0 = micros();
    while (sdByte(0xFF) != 0xFF) if (micros() - t0 > 1000000) return false;
    return true;
}

static uint8_t sdCmd(uint8_t c, uint32_t arg) {            // (the CRC is off: sd::init() saw to it)
    sdByte(0xFF);
    sdByte(0x40 | c);
    for (int sh = 24; sh >= 0; sh -= 8) sdByte((uint8_t)(arg >> sh));
    sdByte(0x95);
    uint8_t r;
    int k = 9;
    do r = sdByte(0xFF); while ((r & 0x80) && --k);
    return r;
}

static bool sdWrite(uint32_t lba, const uint8_t *src) {
    GPIOA->BSHR = 1u << 4;                                 // the panel deselected
    uint16_t lcd = (uint16_t)SPI1->CTLR1;
    sdSpi(0x34C);                                          // master, software NSS, 12 MHz
    (void)SPI1->DATAR; (void)SPI1->STATR;
    GPIOB->BCR = SD_CS;
    bool ok = sdReady() && sdCmd(58, 0) == 0;              // READ_OCR: blocks or bytes?
    if (ok) {
        bool hc = sdByte(0xFF) & 0x40;
        for (int i = 3; i; i--) sdByte(0xFF);
        ok = sdCmd(24, hc ? lba : lba << 9) == 0;
    }
    if (ok) {
        sdByte(0xFF);
        sdByte(0xFE);
        for (int i = 0; i < 512; i++) sdByte(src[i]);
        sdByte(0xFF); sdByte(0xFF);                        // the CRC16, unchecked
        ok = (sdByte(0xFF) & 0x1F) == 5 && sdReady();      // accepted, then programmed
    }
    GPIOB->BSHR = SD_CS;
    sdByte(0xFF);
    sdSpi(lcd);
    return ok;
}
#endif
