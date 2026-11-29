// ESCAPE FROM GRID CITY: a wireframe stealth game for the CHGame.
//
// You are stuck in a VR training sim. Each room is an 8x8 isometric grid:
// grab the keycard, reach the exit pad, and don't get seen.
//
// Files:
//   GridCity.ino  setup, the frame loop, screens and sound
//   config.h      build switches and the palette slots
//   Rooms.h       the rooms, as text maps
//   Game.*        the rules: player, guards, sight, noise, alerts (no drawing)
//   Render.*      the isometric renderer, HUD and screens
#include <CHGame.h>
#include "config.h"
#include "Game.h"
#include "Render.h"
#include "Rooms.h"
#include <stdio.h>

using namespace game;

// ---------------------------------------------------------------------------
// Sound

AUDIO_STEPS(S_ALERT)  = { AUDIO_STEP(1200, 2400, 60), AUDIO_STEP(2400, 0, 40), AUDIO_REST(20),
                          AUDIO_STEP(2400, 0, 60) };
AUDIO_STEPS(S_CARD)   = { AUDIO_STEP(1800, 0, 40), AUDIO_STEP(2700, 0, 70) };
AUDIO_STEPS(S_KO)     = { AUDIO_STEP(300, 120, 90) };
AUDIO_STEPS(S_CAUGHT) = { AUDIO_STEP(900, 200, 400) };
AUDIO_STEPS(S_CLEAR)  = { AUDIO_STEP(1300, 0, 60), AUDIO_STEP(1700, 0, 60), AUDIO_STEP(2600, 0, 140) };
AUDIO_STEPS(S_HUH)    = { AUDIO_STEP(700, 1100, 70) };
AUDIO_STEPS(S_LOCKED) = { AUDIO_STEP(400, 0, 60), AUDIO_REST(30), AUDIO_STEP(400, 0, 60) };
AUDIO_STEPS(S_BEEP)   = { AUDIO_STEP(2000, 0, 25) };
AUDIO_STEPS(S_SELECT) = { AUDIO_STEP(1500, 3000, 50) };
AUDIO_STEPS(S_SHOT)   = { AUDIO_STEP(3000, 600, 50) };
AUDIO_STEPS(S_SWISH)  = { AUDIO_STEP(2500, 4500, 40) };
AUDIO_STEPS(S_PLACE)  = { AUDIO_STEP(900, 0, 30), AUDIO_STEP(1400, 0, 30) };
AUDIO_STEPS(S_MENU)   = { AUDIO_STEP(2200, 0, 15) };

enum Sfx : uint8_t { FX_ALERT, FX_CARD, FX_KO, FX_CAUGHT, FX_CLEAR, FX_HUH, FX_LOCKED, FX_BEEP, FX_SELECT,
                    FX_SHOT, FX_SWISH, FX_PLACE, FX_MENU };
const audio::Effect SOUNDS[] = {
    AUDIO_EFFECT(S_ALERT, 6), AUDIO_EFFECT(S_CARD, 4), AUDIO_EFFECT(S_KO, 4),
    AUDIO_EFFECT(S_CAUGHT, 8), AUDIO_EFFECT(S_CLEAR, 7), AUDIO_EFFECT(S_HUH, 3),
    AUDIO_EFFECT(S_LOCKED, 3), AUDIO_EFFECT(S_BEEP, 1 | audio::SOFT), AUDIO_EFFECT(S_SELECT, 2),
    AUDIO_EFFECT(S_SHOT, 5), AUDIO_EFFECT(S_SWISH, 3), AUDIO_EFFECT(S_PLACE, 3), AUDIO_EFFECT(S_MENU, 1),
};

static void playSounds(uint16_t bits) {
    // The most important first: one effect sounds at a time.
    static const uint16_t ORDER[11][2] = {
        { SND_CAUGHT, FX_CAUGHT }, { SND_CLEAR, FX_CLEAR }, { SND_ALERT, FX_ALERT }, { SND_KO, FX_KO },
        { SND_SHOT, FX_SHOT }, { SND_SWISH, FX_SWISH }, { SND_CARD, FX_CARD }, { SND_HUH, FX_HUH },
        { SND_PLACE, FX_PLACE }, { SND_LOCKED, FX_LOCKED }, { SND_BEEP, FX_BEEP } };
    for (uint8_t i = 0; i < 11; i++)
        if (bits & ORDER[i][0]) { audio::sfx(ORDER[i][1]); return; }
}

// ---------------------------------------------------------------------------
// Saving: the best rank in each room.

struct SaveData { uint8_t best[MAX_ROOMS]; };
static const uint32_t MAGIC = save::magic("EGCY");
static SaveData saved;
static bool dirty;

// ---------------------------------------------------------------------------

static uint8_t lastLevel;
static uint8_t prevBest;          // the room's best before this clear, for the results screen

static void toTitle() {
    S.screen = TITLE;
    loadMap(TITLE_MAP);
    chgame.clearButtonState();
}

static uint8_t mapSel;

// The city map, with the cursor on the first room you haven't cleared.
static void toMap() {
    S.screen = SELECT;
    mapSel = 0;
    while (mapSel + 1 < ROOM_COUNT && saved.best[mapSel]) mapSel++;
    chgame.clearButtonState();
}

static bool roomOpen(uint8_t i) { return i == 0 || saved.best[i - 1]; }

static void startRoom(uint8_t r) {
    S.screen = PLAY;
    loadRoom(r);
    cameraReset();
    lastLevel = 0xFF;
    chgame.clearButtonState();
}

// The floor grid and the void turn red in an alert: two palette slots, so
// it costs nothing to draw.
static void alertColours(uint8_t level) {
    if (level == lastLevel) return;
    lastLevel = level;
    pal::setFx(C_GRID, level == ALERT ? 0x512 : PALETTE[C_GRID]);
    pal::setFx(C_BG,   level == ALERT ? 0x100 : PALETTE[C_BG]);
}

#if CHGAME_DEBUG
// Test commands for scripts (say G / say W 3 4 / say R 1):
//   G        print the state       W x y   put the player on tile x, y
//   R n      start room n            U g x y f  park guard g on a tile, facing f
//   C n      mark rooms 0..n-1 cleared (for the city map)
static bool debugHook(char cmd, const char *args) {
    char b[96];
    switch (cmd) {
    case 'G': {
        int n = snprintf(b, sizeof b, "scr=%d room=%d p=%d,%d f%d eq=%d lvl=%d alerts=%d ko=%d card=%d rank=%d",
                         S.screen, S.room, S.p.x, S.p.y, S.p.face, S.equip, S.level, S.alerts, S.kos, S.hasCard, S.rank);
        for (int i = 0; i < S.ng; i++)
            n += snprintf(b + n, sizeof b - n, " g%d=%d,%d,s%d,f%d", i, S.g[i].x, S.g[i].y, S.g[i].st, S.g[i].face);
        dbg::print(b); dbg::print("\n");
        return true;
    }
    case 'W': {
        int x = dbg::parseNum(args, 10), y = dbg::parseNum(args, 10);
        S.p.x = x * TILE + 128; S.p.y = y * TILE + 128;
        return true;
    }
    case 'U': {                         // U g x y face: park guard g there, looking that way
        Guard &g = S.g[dbg::parseNum(args, 10) % MAXG];
        int x = dbg::parseNum(args, 10), y = dbg::parseNum(args, 10);
        g.x = x * TILE + 128; g.y = y * TILE + 128;
        g.face = g.base = (uint8_t)dbg::parseNum(args, 10);
        g.st = LOOK; g.timer = 600;
        return true;
    }
    case 'R': startRoom(dbg::parseNum(args, 10)); return true;
    case 'C': {                         // C n: count rooms 0..n-1 as cleared (rank B)
        int n = dbg::parseNum(args, 10);
        for (int i = 0; i < MAX_ROOMS; i++) saved.best[i] = i < n ? 3 : 0;
        return true;
    }
    }
    return false;
}
#endif

void setup() {
    chgame.boot();
    dbg::begin("EGCY " EGC_VERSION);
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(PALETTE);
    pal::setCycling(false);           // slots 14 and 15 are ordinary colours here
    audio::begin(SOUNDS, sizeof(SOUNDS) / sizeof(SOUNDS[0]));
    save::load(MAGIC, 2, saved);
    chgame.setFrameRate(EGC_FPS);
    toTitle();
#if CHGAME_DEBUG
    dbg::hook = debugHook;
#endif
}

void loop() {
    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();
    dbg::markUpdateStart();
    uint8_t held = chgame.buttons(), hit = chgame.justPressedMask();
    static uint8_t was;
    uint8_t let = was & ~held;                // released this frame
    was = held;
    uint32_t f = chgame.frameCount;

    switch (S.screen) {
    case TITLE:
        if (hit & (A_BUTTON | START_BUTTON)) { audio::sfx(FX_SELECT); toMap(); }
        break;
    case SELECT: {
        // Left and right step through the rooms, up and down a row of four.
        int step = (hit & RIGHT_BUTTON) ? 1 : (hit & LEFT_BUTTON) ? -1 :
                   (hit & DOWN_BUTTON) ? 4 : (hit & UP_BUTTON) ? -4 : 0;
        int n = mapSel + step;
        if (step && n >= 0 && n < ROOM_COUNT) { mapSel = (uint8_t)n; audio::sfx(FX_MENU); }
        if (hit & A_BUTTON) {
            if (roomOpen(mapSel)) { audio::sfx(FX_SELECT); startRoom(mapSel); }
            else audio::sfx(FX_LOCKED);
        } else if (hit & B_BUTTON) toTitle();
        break;
    }
    case PLAY:
        if (hit & START_BUTTON) { S.screen = PAUSE; break; }
        if ((hit & SELECT_BUTTON) && S.items != 1) {   // hold SELECT: the item menu
            S.screen = ITEMS; S.menuSel = S.equip; S.aiming = false;
            audio::sfx(FX_MENU);
            break;
        }
        tick(held, hit, let);
        cameraTick();
        playSounds(S.snd);
        if (S.screen == CLEAR) {
            prevBest = saved.best[S.room];
            if (S.rank > prevBest) { saved.best[S.room] = S.rank; dirty = true; }
        }
        break;
    case PAUSE:
        if (hit & START_BUTTON) S.screen = PLAY;
        else if (hit & B_BUTTON) toMap();
        break;
    case ITEMS: {
        // Up and down step through what you have; letting go of SELECT equips it.
        int step = (hit & DOWN_BUTTON) ? 1 : (hit & UP_BUTTON) ? -1 : 0;
        if (step) {
            uint8_t sel = S.menuSel;
            do sel = (uint8_t)((sel + IT_COUNT + step) % IT_COUNT); while (!(S.items & (1 << sel)));
            S.menuSel = sel;
            audio::sfx(FX_MENU);
        }
        if (!(held & SELECT_BUTTON)) {
            S.equip = S.menuSel;
            S.screen = PLAY;
            chgame.clearButtonState();
        }
        break;
    }
    case CAUGHT:
        if (hit & A_BUTTON) startRoom(S.room);
        else if (hit & B_BUTTON) toMap();
        break;
    case CLEAR:
        if (hit & A_BUTTON) {
            if (S.room + 1 < ROOM_COUNT) startRoom(S.room + 1); else toMap();
        } else if (hit & B_BUTTON) startRoom(S.room);
        else if (hit & START_BUTTON) toMap();
        break;
    }
    alertColours(S.screen == TITLE || S.screen == SELECT ? HIDDEN : S.level);
    pal::tick();
    audio::update();

    gfx_wait();
    dbg::markRenderStart();
    if (dirty) dirty = !save::store(MAGIC, 2, saved);
    pal::commit();
    switch (S.screen) {
    case TITLE:  renderTitle(f); break;
    case SELECT: renderSelect(mapSel, saved.best, f); break;
    case PLAY:   renderPlay(f); break;
    case PAUSE:  renderPlay(f); renderPause(); break;
    case ITEMS:  renderPlay(f); renderItems(); break;
    case CAUGHT: renderCaught(f); break;
    case CLEAR:  renderClear(prevBest); break;
    }
    dbg::markRenderEnd();
    gfx_flushAsync();
}
