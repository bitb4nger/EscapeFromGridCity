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
#include "CardScan.h"
#include <Fat.h>                    // CHSd: the card (CardScan.cpp); here too, so the simulator brings its pretend card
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
AUDIO_STEPS(S_CHAFF) = { AUDIO_STEP(900, 0, 20), AUDIO_STEP(1500, 0, 20), AUDIO_STEP(700, 0, 20),
                         AUDIO_STEP(1800, 0, 20), AUDIO_STEP(1100, 0, 40) };
AUDIO_STEPS(S_CRYSTAL) = { AUDIO_STEP(2000, 0, 30), AUDIO_STEP(2600, 0, 30), AUDIO_STEP(3200, 0, 30),
                           AUDIO_STEP(4000, 0, 70) };

enum Sfx : uint8_t { FX_ALERT, FX_CARD, FX_KO, FX_CAUGHT, FX_CLEAR, FX_HUH, FX_LOCKED, FX_BEEP, FX_SELECT,
                    FX_SHOT, FX_SWISH, FX_PLACE, FX_MENU, FX_CRYSTAL, FX_CHAFF };
const audio::Effect SOUNDS[] = {
    AUDIO_EFFECT(S_ALERT, 6), AUDIO_EFFECT(S_CARD, 4), AUDIO_EFFECT(S_KO, 4),
    AUDIO_EFFECT(S_CAUGHT, 8), AUDIO_EFFECT(S_CLEAR, 7), AUDIO_EFFECT(S_HUH, 3),
    AUDIO_EFFECT(S_LOCKED, 3), AUDIO_EFFECT(S_BEEP, 1 | audio::SOFT), AUDIO_EFFECT(S_SELECT, 2),
    AUDIO_EFFECT(S_SHOT, 5), AUDIO_EFFECT(S_SWISH, 3), AUDIO_EFFECT(S_PLACE, 3), AUDIO_EFFECT(S_MENU, 1),
    AUDIO_EFFECT(S_CRYSTAL, 4), AUDIO_EFFECT(S_CHAFF, 3),
};

static void playSounds(uint16_t bits) {
    // The most important first: one effect sounds at a time.
    static const uint16_t ORDER[13][2] = {
        { SND_CAUGHT, FX_CAUGHT }, { SND_CLEAR, FX_CLEAR }, { SND_ALERT, FX_ALERT }, { SND_KO, FX_KO },
        { SND_SHOT, FX_SHOT }, { SND_SWISH, FX_SWISH }, { SND_CRYSTAL, FX_CRYSTAL }, { SND_CARD, FX_CARD },
        { SND_HUH, FX_HUH }, { SND_PLACE, FX_PLACE }, { SND_LOCKED, FX_LOCKED }, { SND_BEEP, FX_BEEP },
        { SND_CHAFF, FX_CHAFF } };
    for (uint8_t i = 0; i < 13; i++)
        if (bits & ORDER[i][0]) { audio::sfx(ORDER[i][1]); return; }
}

// ---------------------------------------------------------------------------
// Saving: a byte per room. The low 3 bits are the best rank (0 = not
// cleared); the top bit is set once you have got out with its data crystal.
// (v0.3 saves load unchanged: their top bits are clear.)

// Version 3 grew from 16 rooms to 32 and keeps a few counts for someone
// who likes to know things about you.
struct SaveData {
    uint8_t  best[MAX_ROOMS];
    uint16_t catches;               // times caught, ever
    uint16_t kos;                   // guards knocked out, ever
    uint16_t clears;                // rooms cleared, ever
    uint16_t serial;                // goes up with every save: the newer of two wins
};
static const uint8_t CRYSTAL_BIT = 0x80;
static const uint8_t SAVE_VERSION = 3;
static const uint32_t MAGIC = save::magic("EGCY");
static SaveData saved;
static bool dirty;
static bool saveFailed;           // neither the card nor the flash took it (the title says so)

// ---------------------------------------------------------------------------

// The save goes in GRIDCITY.SAV on the SD card. The console's own two save pages
// are shared by every game, so other games' saves push this one out: they are
// only for when the card has no save file.
static void storeSave() {
    saved.serial++;
    saveFailed = !cardStore(&saved, sizeof saved) && !save::store(MAGIC, SAVE_VERSION, saved);
    dirty = saveFailed;
}

static void loadSave() {
    save::load(MAGIC, SAVE_VERSION, saved);
    SaveData c;
    if (!cardLoad(&c, sizeof c)) return;
    if ((int16_t)(c.serial - saved.serial) > 0) saved = c;
    else dirty = true;                    // a new save file: what the flash had goes in it
}

static uint8_t lastLevel;
static int8_t  fading;            // -1 fading out (then the title), 1 fading in, 0 not
// Dev mode: the Konami code on the title screen (up up down down left right
// left right B A) turns it on or off until you switch off. Every item in
// every room, and more of what they use.
static bool    devMode;
static uint8_t konami;            // how much of the code has been pressed
static uint8_t district;          // the map being shown (DISTRICTS), and its colours
static uint8_t prevBest;          // the room's best before this clear, for the results screen
static bool    crystalNew;        // this clear brought a crystal out
static int8_t  logIdx = -1;       // the data log this clear unlocked (LOG_COUNT: the ending), or -1
static bool    logShow;           // the results screen has moved on to it
static uint32_t logStart;         // the frame it opened, for the typing

static inline uint8_t rankOf(uint8_t i) { return saved.best[i] & 7; }
static uint8_t crystalsHeld() {
    uint8_t n = 0;
    for (uint8_t i = 0; i < MAIN_ROOMS; i++) if (saved.best[i] & CRYSTAL_BIT) n++;
    return n;
}
static uint8_t crystalsTotal() {
    uint8_t n = 0;
    for (uint8_t i = 0; i < MAIN_ROOMS; i++) if (roomHasCrystal(i)) n++;
    return n;
}
static bool secretOpen() { return crystalsHeld() >= crystalsTotal(); }

static void toTitle() {
    S.screen = TITLE;
    loadMap(TITLE_MAP);
    district = 0; districtPalette(0); lastLevel = 0xFF;
    chgame.clearButtonState();
}

static uint8_t mapSel;

// The city map, with the cursor on the first room you haven't cleared.
// The map shows one district at a time. Null Harbor opens once VR-00 is clear.
static bool harbourOpen() { return rankOf(SECRET_ROOM) != 0; }

static void showDistrict(uint8_t d) {
    district = d;
    const District &D = DISTRICTS[d];
    mapSel = D.first;
    while (mapSel + 1 < D.first + D.count && rankOf(mapSel)) mapSel++;
    districtPalette(d);
    lastLevel = 0xFF;
}

static void toMap() {
    S.screen = SELECT;
    // From VR-00 (cleared), on to the harbour; otherwise the room's own map.
    // (Never a district that's locked: after the save is erased, say.)
    showDistrict(harbourOpen() && (S.room == SECRET_ROOM || districtOf(S.room)) ? 1 : 0);
    chgame.clearButtonState();
}

static bool roomOpen(uint8_t i) {
    if (i == SECRET_ROOM) return secretOpen();
    if (i == DISTRICTS[1].first) return harbourOpen();
    return i == 0 || rankOf(i - 1);
}

// ---------------------------------------------------------------------------
// Radio calls and the ending: text typed out a page at a time ('|' turns a
// page). A shows the rest of a page, then turns it; START skips.
static const uint8_t CALL_BIT = 0x40;     // a room's call has been heard (save byte)
static const char *commsPtr;              // the page being shown
static uint8_t commsWho;
static uint32_t commsStart;
static int8_t endStep = -1;               // the ending's page, or -1 in a room's call
static int8_t endChoice = -1;             // on the last question: 0 NO, 1 YES
static char reading[480];                 // what the Archivist reads in you

static void showComms(uint8_t who, const char *text) {
    commsWho = who; commsPtr = text; commsStart = chgame.frameCount;
}
static int pageLen(const char *p) { int n = 0; while (p[n] && p[n] != '|') n++; return n; }

static uint8_t crystalsAll() {               // both districts
    uint8_t n = 0;
    for (uint8_t i = 0; i < ROOM_COUNT; i++) if (saved.best[i] & CRYSTAL_BIT) n++;
    return n;
}
static uint8_t crystalsAllTotal() {
    uint8_t n = 0;
    for (uint8_t i = 0; i < ROOM_COUNT; i++) if (roomHasCrystal(i)) n++;
    return n;
}

// The Archivist reads you: the save's counts and the other games on your
// card. Built once, as he starts talking.
// (Built with put()/num(), not snprintf: printf would cost the release build
// about 5 KB.)
static char *rp;
static void put(const char *t) { while (*t > 1 && rp < reading + sizeof reading - 1) *rp++ = *t++; *rp = 0; }   // (to \0 or \1)
static void num(unsigned v) { char d[6]; int n = 0; do { d[n++] = '0' + v % 10; v /= 10; } while (v); while (n) { char c[2] = { d[--n], 0 }; put(c); } }
// What he says about the other games on your card, as one string: a
// line's keys ('|' between them), \2, the line, \1. A title holding any of
// a line's keys gets that line. Bateske's casino games, the community's,
// and the ones made at home.
static const char GAMES[] =
    "VECTOR\2TANKS. YOU HIDE IN\nARMOUR LIKE YOU\nHIDE IN THE DARK.\1"
    "SKYLARK\2YOU'D RATHER FLY\nAWAY THAN FACE\nWHAT YOU ARE.\1"
    "GUNN\2GUNS AND LOOT. HERE\nYOU CREEP. WHICH\nONE IS REALLY YOU?\1"
    "BRAWL\2YOU PUNCH THROUGH\nTIME. I KEEP IT.\1"
    "CIRCUIT\2I'VE SEEN YOUR\nWIRING. PANIC IS\nTHE RIGHT WORD.\1"
    "THEFT\2A CAR THIEF. THE\nGUARDS WOULD LIKE\nA WORD.\1"
    "BALL\2BOUNCING OFF WALLS.\nYOU'D KNOW ALL\nABOUT THAT.\1"
    "EMBER\2A LITTLE FIRE.\nTHE GRID BURNS TOO.\1"
    "JACK|POKER|SOLIT\2YOU COUNT CARDS.\nI COUNT YOU.\1"
    "ROUL|SLOT|BINGO|CRAPS\2A GAMBLER. YOU BET\nON THIS MACHINE TOO.\1"
    "CHE|GAMM\2TEN MOVES AHEAD?\nI PLANNED ELEVEN.\1"
    "WORD|CROSS\2HALE PICKED EVERY\nWORD YOU HEAR.\1"
    "MAHJ|DOMIN\2MATCHING PAIRS.\nLIKE YOU AND ECHO.\1";
static bool anyOf(const char *t, const char *keys) {   // keys end at \2
    char k[8];
    while (*keys != 2) {
        uint8_t n = 0;
        while (*keys != 2 && *keys != '|') { if (n < 7) k[n++] = *keys; keys++; }
        k[n] = 0;
        if (*keys == '|') keys++;
        if (strstr(t, k)) return true;
    }
    return false;
}
static void putTitle(const char *t) {          // at most 16 letters: one line of the call screen
    char nm[17]; strncpy(nm, t, 16); nm[16] = 0; put(nm);
}

static void readMind() {
    rp = reading;
    put("I AM THE ARCHIVIST.\nI KEEP WHAT YOU\nFORGET. LET ME READ\nYOU, COPY 41.|CAUGHT ");
    uint16_t c = saved.catches;
    num(c);
    put(" TIMES.\n");
    put(c == 0 ? "NEVER? ...LIAR.\n" : c > 20 ? "SLOPPY. I WATCHED.\n" : "I SAW EVERY ONE.\n");
    num(saved.kos);
    put(" GUARDS PUT DOWN.\nAND HALE IS THE\nMONSTER?|");
    uint8_t held = crystalsAll(), all = crystalsAllTotal();
    if (held >= all) put("EVERY CRYSTAL. YOU\nWANT TO BE WHOLE.\nHOW TOUCHING.|");
    else { put("YOU LEFT "); num(all - held); put(" PIECES\nOF YOURSELF BEHIND.\nCARELESS.|"); }
    // Up to three of the other games on the card, a page each: the first
    // three he has something to say about, else one he doesn't.
    uint8_t said = 0;
    uint16_t used = 0;                                  // which lines (bits)
    for (uint8_t i = 0; i < cardCount() && said < 3; i++) {
        const char *t = cardTitle(i), *p = GAMES;
        for (uint8_t k = 0; *p; k++) {
            const char *keys = p;
            while (*p != 2) p++;
            const char *line = ++p;
            while (*p != 1) p++;
            p++;
            if ((used >> k) & 1 || !anyOf(t, keys)) continue;
            used |= 1 << k;
            putTitle(t); put(rp[-1] == '.' ? "\n" : ".\n"); put(line); put("|");   // (GUNN CO. has its own)
            said++;
            break;
        }
    }
    if (!said) {
        if (!cardCount()) put("NO OTHER GAMES ON\nYOUR CARD. I'M ALL\nYOU HAVE.|");
        else { putTitle(cardTitle(0)); put("?\nSTRANGE TASTE.\nI'LL ALLOW IT.|"); }
    }
    put("YOU CAN'T HIT WHAT\nREADS YOU. GO ON.\nTRY.");
}

static void startRoom(uint8_t r, bool calls = true) {
    S.screen = PLAY;
    loadRoom(r);
    if (district != districtOf(r)) { district = districtOf(r); districtPalette(district); }
    if (saved.best[r] & CRYSTAL_BIT) S.crystX = 0xFF;     // already yours
    if (secretOpen()) S.items |= 1 << IT_CAMO;            // every crystal: the camo
    if (devMode) {                                        // everything, and plenty of it
        S.items = (1 << IT_COUNT) - 1;
        if (S.ammo[IT_PISTOL] < 6) S.ammo[IT_PISTOL] = 6;
        S.ammo[IT_DECOY] = 4;
        if (S.ammo[IT_CHAFF] < 4) S.ammo[IT_CHAFF] = 4;
    }
    cameraReset();
    lastLevel = 0xFF;
    logIdx = -1; logShow = false;
    endStep = -1; endChoice = -1;
    // Its radio call, the first time.
    if (calls && !(saved.best[r] & CALL_BIT)) {
        if (r == BOSS_ROOM) { readMind(); showComms(ARCHIVIST, reading); S.screen = COMMS; }
        for (uint8_t i = 0; i < CALL_COUNT; i++)
            if (CALLS[i].room == r) { showComms(CALLS[i].who, CALLS[i].text); S.screen = COMMS; }
    }
    chgame.clearButtonState();
}

// The ending's pages: Echo; then, with every crystal, the question, else his
// regret; then the way out or Hale's way.
static void endingPage() {
    endChoice = -1;
    switch (endStep) {
    case 0: showComms(ECHO, END_ECHO); break;
    case 1:
        if (crystalsAll() >= crystalsAllTotal()) { showComms(ECHO, END_ASK); endChoice = 0; }
        else { showComms(ECHO, END_SHORT); endStep = 2; }
        break;
    case 3: showComms(0xFF, END_FREE); break;
    default: showComms(HALE, END_HALE); endStep = 4; break;
    }
}

// The floor grid and the void turn red in an alert: two palette slots, so
// it costs nothing to draw.
static void alertColours(uint8_t level) {
    if (level == lastLevel) return;
    lastLevel = level;
    pal::setFx(C_GRID, level == ALERT ? 0x512 : districtGrid(district));
    pal::setFx(C_BG,   level == ALERT ? 0x100 : PALETTE[C_BG]);
}

#if CHGAME_DEBUG
// Test commands for scripts (say G / say W 3 4 / say R 1):
//   G        print the state       W x y   put the player on tile x, y
//   R n      start room n            U g x y f  park guard g on a tile, facing f
//   C n      mark rooms 0..n-1 cleared (for the city map)
static bool debugHook(char cmd, const char *args) {
    char b[160];
    switch (cmd) {
    case 'G': {
        int n = snprintf(b, sizeof b, "scr=%d room=%d p=%d,%d f%d eq=%d lvl=%d alerts=%d ko=%d card=%d rank=%d",
                         S.screen, S.room, S.p.x, S.p.y, S.p.face, S.equip, S.level, S.alerts, S.kos, S.hasCard, S.rank);
        n += snprintf(b + n, sizeof b - n, " cry=%d/%d", S.hasCrystal, crystalsHeld());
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
    case 'R': startRoom(dbg::parseNum(args, 10), false); return true;   // no radio call
    case 'Z': debugWin(); return true;   // Z: the boss goes down (for the ending's tests)
    case 'V': {                          // V n: start room n with its call, heard or not
        int n = dbg::parseNum(args, 10);
        saved.best[n] &= ~CALL_BIT;
        startRoom(n);
        return true;
    }
    case 'C': {                         // C n: count rooms 0..n-1 as cleared (rank B)
        int n = dbg::parseNum(args, 10);
        for (int i = 0; i < MAX_ROOMS; i++) saved.best[i] = i < n ? 3 : 0;
        return true;
    }
    case 'E': {                         // E n: equip item n, if it's held
        int n = dbg::parseNum(args, 10);
        if (n >= 0 && n < IT_COUNT && (S.items & (1 << n))) S.equip = (uint8_t)n;
        return true;
    }
    case 'O': {                          // O: forget the save in RAM and load it again, as a power-on does
        memset(&saved, 0, sizeof saved);
        char b[64];
        loadSave();
        bool ok = cardSaves();
        snprintf(b, sizeof b, "card=%d best=%d,%d,%d,%d clears=%u", ok, saved.best[0], saved.best[1], saved.best[2], saved.best[3], saved.clears);
        dbg::print(b); dbg::print("\n");
        return true;
    }
    case 'Y': {                         // Y: the SD card's games and the save's counts
        char b[64];
        snprintf(b, sizeof b, "card=%d caught=%u kos=%u clears=%u", cardCount(), saved.catches, saved.kos, saved.clears);
        dbg::print(b); dbg::print("\n");
        for (uint8_t i = 0; i < cardCount(); i++) { dbg::print(cardTitle(i)); dbg::print("\n"); }
        return true;
    }
    case 'X': {                         // X n: hold the data crystals of the first n crystal rooms
        int n = dbg::parseNum(args, 10);
        for (int i = 0; i < ROOM_COUNT; i++) {
            saved.best[i] &= ~CRYSTAL_BIT;
            if (roomHasCrystal(i) && n > 0) { saved.best[i] |= CRYSTAL_BIT; n--; }
        }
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
    gfx_wait();
    cardScan();                       // before the first flush: the card shares the panel's bus
    loadSave();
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
    static uint32_t pausedAt;                 // when START last paused, for its double tap
    uint8_t let = was & ~held;                // released this frame
    was = held;
    uint32_t f = chgame.frameCount;

    switch (S.screen) {
    case TITLE: {
        static const uint8_t CODE[10] = { UP_BUTTON, UP_BUTTON, DOWN_BUTTON, DOWN_BUTTON, LEFT_BUTTON,
                                          RIGHT_BUTTON, LEFT_BUTTON, RIGHT_BUTTON, B_BUTTON, A_BUTTON };
        if (hit) {
            if (hit & CODE[konami]) {
                if (++konami == 10) { konami = 0; devMode = !devMode; audio::sfx(FX_CRYSTAL); break; }
            } else konami = (hit & UP_BUTTON) ? 1 : 0;
        }
        if ((hit & (A_BUTTON | START_BUTTON)) && !konami) { audio::sfx(FX_SELECT); toMap(); }
        break;
    }
    case SELECT: {
        // Left and right step through the rooms, up and down a row of four.
        int step = (hit & RIGHT_BUTTON) ? 1 : (hit & LEFT_BUTTON) ? -1 :
                   (hit & DOWN_BUTTON) ? 4 : (hit & UP_BUTTON) ? -4 : 0;
        const District &D = DISTRICTS[district];
        int n = mapSel - D.first + step;
        bool ok = n >= 0 && (n < D.count || (district == 0 && D.first + n == SECRET_ROOM && secretOpen()));
        if (step && ok) { mapSel = (uint8_t)(D.first + n); audio::sfx(FX_MENU); }
        if ((hit & SELECT_BUTTON) && harbourOpen()) { showDistrict(district ^ 1); audio::sfx(FX_MENU); }
        if (hit & A_BUTTON) {
            if (roomOpen(mapSel)) { audio::sfx(FX_SELECT); startRoom(mapSel); }
            else audio::sfx(FX_LOCKED);
        } else if (hit & B_BUTTON) toTitle();
        break;
    }
    case PLAY:
        if (hit & START_BUTTON) { S.screen = PAUSE; pausedAt = f; break; }
        if ((hit & SELECT_BUTTON) && S.items != 1) {   // hold SELECT: the item menu
            S.screen = ITEMS; S.menuSel = S.equip; S.aiming = false;
            audio::sfx(FX_MENU);
            break;
        }
        tick(held, hit, let);
        cameraTick();
        playSounds(S.snd);
        if (S.screen == CAUGHT || S.screen == CLEAR) {
            if (saved.kos < 60000) saved.kos += S.kos;
            if (S.screen == CAUGHT && saved.catches < 60000) saved.catches++;
            if (S.screen == CLEAR && saved.clears < 60000) saved.clears++;
            dirty = true;
        }
        if (S.screen == CLEAR) {
            prevBest = rankOf(S.room);
            if (S.rank > prevBest) { saved.best[S.room] = (saved.best[S.room] & CRYSTAL_BIT) | S.rank; dirty = true; }
            logIdx = -1; logShow = false;
            crystalNew = false;
            if (S.hasCrystal && !(saved.best[S.room] & CRYSTAL_BIT)) {
                saved.best[S.room] |= CRYSTAL_BIT; dirty = true;
                crystalNew = true;
                if (S.room < MAIN_ROOMS) logIdx = (int8_t)(crystalsHeld() - 1);
            }
            if (S.room == SECRET_ROOM) logIdx = LOG_COUNT;
        }
        break;
    case PAUSE:
        if (hit & START_BUTTON) {
            S.screen = PLAY;
            // A double tap (inside 0.4 s) puts everything away, an aimed pistol too.
            if (f - pausedAt < 12) { S.equip = IT_HANDS; S.aiming = false; }
        }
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
    case COMMS:
    case ENDING: {
        if (fading) break;                                             // fading out to the title
        int len = pageLen(commsPtr);
        bool done = (int)(f - commsStart) * 2 >= len;
        if (endChoice >= 0 && done && (hit & (LEFT_BUTTON | RIGHT_BUTTON))) { endChoice ^= 1; audio::sfx(FX_MENU); }
        bool skip = (hit & START_BUTTON) && S.screen == COMMS;
        if (!(hit & A_BUTTON) && !skip) break;
        if (!done && !skip) { commsStart = f - len; break; }          // the rest of the page
        audio::sfx(FX_SELECT);
        if (commsPtr[len] == '|' && !skip) { showComms(commsWho, commsPtr + len + 1); break; }
        if (S.screen == COMMS) {                                     // into the room
            saved.best[S.room] |= CALL_BIT; dirty = true;
            S.screen = PLAY; chgame.clearButtonState();
            break;
        }
        // The ending.
        if (endStep == 1) {
            if (endChoice == 1) {                                      // YES: he goes, and so does it all
                uint16_t n = saved.serial;
                memset(&saved, 0, sizeof saved);
                saved.serial = n;                                      // still the newest
                dirty = true;
                S.room = 0;                                            // the map starts over in Grid City
                endStep = 3;
            } else endStep = 2;
            endingPage();
        } else if (endStep == 0) { endStep = 1; endingPage(); }
        else if (endStep == 2) endingPage();
        else fading = -1;                                              // after the last page: fade out
        break;
    }
    case CLEAR:
        // A data crystal brought out: A reads its log before moving on.
        if (logIdx >= 0 && !logShow) {
            if (hit & A_BUTTON) { logShow = true; logStart = f; audio::sfx(FX_SELECT); break; }
        } else if (hit & A_BUTTON) {
            // Back to the map after a district's last room, VR-00, or the log that opens it.
            if (S.room == BOSS_ROOM) { S.screen = ENDING; endStep = 0; endingPage(); break; }
            const District &D = DISTRICTS[districtOf(S.room)];
            bool map = S.room + 1 >= D.first + D.count || logIdx == LOG_COUNT - 1;
            if (map) toMap(); else startRoom(S.room + 1);
            break;
        }
        if (hit & B_BUTTON) startRoom(S.room);
        else if (hit & START_BUTTON) toMap();
        break;
    }
    if (fading < 0) {                                     // the ending fades out, then the title in
        uint8_t l = pal::fade();
        if (l) pal::setFade(l - 1); else { toTitle(); fading = 1; }
    } else if (fading > 0) {
        uint8_t l = pal::fade();
        if (l < 16) pal::setFade(l + 1); else fading = 0;
    }
    alertColours(S.screen == TITLE || S.screen == SELECT ? HIDDEN : S.level);
    pal::tick();
    audio::update();

    gfx_wait();
    dbg::markRenderStart();
    if (dirty) storeSave();
    pal::commit();
    switch (S.screen) {
    case TITLE: {
        renderTitle(f);
        text35(2, 112, saveFailed ? "SAVE FAIL" : cardSaves() ? "CARD SAVE" : cardFound() ? "NO SAV FILE" : "NO CARD",
               saveFailed ? C_ALERT : cardSaves() ? C_PLAYER : C_GRAY);
        if (devMode) text35(94, 112, "DEV MODE", C_YELLOW);
        break;
    }
    case SELECT: renderSelect(mapSel, saved.best, f, district, harbourOpen()); break;
    case PLAY:   renderPlay(f); break;
    case PAUSE:  renderPlay(f); renderPause(f); break;
    case ITEMS:  renderPlay(f); renderItems(); break;
    case CAUGHT: renderCaught(f); break;
    case COMMS:
    case ENDING: renderComms(commsWho, commsPtr, pageLen(commsPtr), f - commsStart, endChoice); break;
    case CLEAR:
        if (logShow) renderLog((uint8_t)logIdx, f - logStart);
        else renderClear(prevBest, logIdx, crystalNew);
        break;
    }
    dbg::markRenderEnd();
    gfx_flushAsync();
}
