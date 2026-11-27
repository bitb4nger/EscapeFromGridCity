// Drawing: the isometric room, the HUD and the screens.
#pragma once
#include <stdint.h>

extern const uint16_t PALETTE[16];

void renderTitle(uint32_t frame);
void renderPlay(uint32_t frame);
void renderPause();
void renderItems();
void renderCaught(uint32_t frame);
void renderClear(uint8_t best);
void renderSelect(uint8_t sel, const uint8_t *best, uint32_t frame);
