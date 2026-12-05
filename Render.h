// Drawing: the isometric room, the HUD and the screens.
#pragma once
#include <stdint.h>

extern const uint16_t PALETTE[16];

void renderTitle(uint32_t frame);
void renderPlay(uint32_t frame);
void cameraReset();                 // a room starts: zoomed in on the player
void cameraTick();                  // one PLAY frame: follow, zoom out in an alert
void renderPause(uint32_t frame);
void renderItems();
void renderCaught(uint32_t frame);
void renderClear(uint8_t best, int8_t log, bool crystal);   // log: the data log it unlocked, or -1
void renderLog(uint8_t idx, uint32_t t);
void renderComms(uint8_t who, const char *text, int len, uint32_t t, int8_t choice);   // a radio call page    // a data log, typed out over t frames
void renderSelect(uint8_t sel, const uint8_t *best, uint32_t frame, uint8_t district, bool harbour);
void districtPalette(uint8_t d);     // a district's wall colours (Null Harbor's are amber)
uint16_t districtGrid(uint8_t d);   // its floor grid colour, for the alert to restore
