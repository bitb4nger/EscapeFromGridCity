// Drawing: the isometric room, the HUD and the screens.
#pragma once
#include <stdint.h>

extern const uint16_t PALETTE[16];

void renderTitle(uint32_t frame);
void renderPlay(uint32_t frame);
void cameraReset();                 // a room starts: zoomed in on the player
void cameraTick();                  // one PLAY frame: follow, zoom out in an alert
void renderPause();
void renderItems();
void renderCaught(uint32_t frame);
void renderClear(uint8_t best, int8_t log);   // log: the data log it unlocked, or -1
void renderLog(uint8_t idx, uint32_t t);    // a data log, typed out over t frames
void renderSelect(uint8_t sel, const uint8_t *best, uint32_t frame);
