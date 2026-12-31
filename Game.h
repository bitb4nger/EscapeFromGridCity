// The rules: player, guards, sight, noise, alerts. No drawing here.
#pragma once
#include <stdint.h>

struct Map;                         // a room's packed floor (Rooms.h)

namespace game {

constexpr int TILE  = 256;          // world units per tile
constexpr int N     = 8;            // tiles per side
constexpr int MAXG  = 5;            // a room has up to 3; the title shows 5
constexpr int MAXL  = 2;
constexpr int MAXC  = 2;            // cameras
constexpr int CAM_VIEW = 1152;      // 4.5 tiles
constexpr int CAM_FOV  = 16;
constexpr int MAX_ROOMS = 32;
constexpr int RAYS  = 9;            // rays in a vision cone
constexpr int VIEW  = 896;          // sight range: 3.5 tiles
constexpr int FOV   = 26;           // half the cone, in 1/256 turns (about 37 degrees)
constexpr int ALERT_FRAMES   = 300; // evasion timer
constexpr int CAUTION_FRAMES = 150;

enum Screen : uint8_t { TITLE, SELECT, PLAY, PAUSE, ITEMS, CLEAR, CAUGHT, COMMS, ENDING };
enum Level  : uint8_t { HIDDEN, CAUTION, ALERT };
enum GState : uint8_t { PATROL, LOOK, INVESTIGATE, CHASE, KO };

// What B does. The first four rooms after VR-02 hand them out one by one.
// Active camo: off; sneaking (fools cameras and drones only); still (fools everyone).
enum : uint8_t { CAMO_OFF, CAMO_SNEAK, CAMO_STILL };

enum Item : uint8_t { IT_HANDS, IT_KNIFE, IT_PISTOL, IT_DECOY, IT_CHAFF, IT_CAMO, IT_COUNT };
constexpr int AIM_RANGE  = 1536;    // pistol: 6 tiles
constexpr int DECOY_FRAMES = 240;
constexpr int DECOY_PULL = 896;     // guards this close go and look

// Sounds the rules ask for this tick (bits).
enum : uint16_t { SND_ALERT = 1, SND_CARD = 2, SND_KO = 4, SND_CAUGHT = 8, SND_CLEAR = 16,
                 SND_HUH = 32, SND_LOCKED = 64, SND_BEEP = 128,
                 SND_SHOT = 256, SND_SWISH = 512, SND_PLACE = 1024, SND_CRYSTAL = 2048, SND_CHAFF = 4096 };

struct Player {
    int16_t x, y;
    uint8_t face;                   // 1/256 turns, 0 = +x, 64 = +y
    bool    crouch, moving;
    int16_t noise;                  // how far this tick's steps are heard
    uint8_t step;                   // walk cycle
};

// What kind of enemy (RoomDef's GuardDef.n, top four bits).
enum GuardType : uint8_t { GT_GUARD, GT_DRONE, GT_DOG, GT_HEAVY, GT_SNIPER, GT_BOSS };

// How far and how wide each kind sees (world units; half the cone in 1/256 turns).
inline void guardSight(uint8_t type, int &range, int &fov) {
    static const int16_t R[6] = { VIEW, 640, 704, VIEW, 1792, 1280 };
    static const uint8_t F[6] = { FOV, 64, FOV, FOV, 8, 18 };
    range = R[type]; fov = F[type];
}

struct Guard {
    int16_t x, y;
    int16_t tx, ty;                 // where it is going
    uint8_t face, base;             // facing, and the facing a look-around sweeps from
    uint8_t st, wp, def;            // state, waypoint, its RoomDef guard
    uint16_t timer;
    uint8_t mark;                   // frames to show "!" or "?"
    bool    sees;
    uint8_t wake;                   // the KO'd guard it is going to wake, or 0xFF
    uint8_t type, hp;               // GuardType; darts left to take (a heavy takes two)
};

struct Cone { int16_t x[RAYS], y[RAYS]; };   // ray ends, world units

struct State {
    Screen  screen;
    uint8_t room;
    uint8_t h[N][N];                // heights, [y][x]
    uint8_t cardX, cardY, exitX, exitY;
    bool    hasCard, onExit;
    uint8_t chaffTimer;             // frames left of chaff: cameras and lasers are jammed
    uint8_t camo;                   // CAMO_*: how well the camo is working
    uint8_t crystX, crystY;         // the room's data crystal (0xFF: none here)
    bool    hasCrystal;             // carrying it (it's yours once you're out)
    Player  p;
    Guard   g[MAXG];
    uint8_t ng;
    uint8_t lx0[MAXL], ly0[MAXL], lx1[MAXL], ly1[MAXL];
    uint8_t nl;
    uint8_t level;                  // Level
    uint16_t alertTimer, cautionTimer;
    int16_t lastX, lastY;           // where the player was last seen
    uint16_t frames;                // time in the room
    uint8_t alerts, kos;
    const char *msg;
    uint8_t msgTimer;
    uint8_t rank;                   // 1 = D ... 5 = S, set when the room is cleared
    bool    ghost, silent;          // badges
    uint16_t snd;                   // SND_* bits for this tick
    // Items.
    uint8_t items;                  // bit per Item unlocked
    uint8_t equip;                  // Item
    uint8_t ammo[IT_COUNT];         // pistol darts, decoys
    bool    aiming;
    uint8_t aim;                    // pistol aim, 1/256 turns
    int16_t decoyX, decoyY;
    uint16_t decoyTimer;
    int16_t shotX, shotY;           // the last dart's end, for its tracer
    uint8_t shotTimer, swishTimer;
    uint8_t menuSel;
    int8_t  carry;                  // the body you are dragging, or -1
    // Cameras.
    uint8_t nc;
    int16_t camX[MAXC], camY[MAXC];
    uint8_t camFace[MAXC];
    bool    camSees[MAXC];
};

extern State S;

void loadMap(const ::Map &map);       // heights only (the title screen)
void loadRoom(uint8_t idx);
void debugWin();                    // debug builds only (unreferenced in release)
void tick(uint8_t held, uint8_t pressed, uint8_t released);   // one PLAY frame
// Where the pistol's laser ends: the first wall or guard (hit: its index, or -1).
void aimRay(int &ex, int &ey, int &hit);
const char *itemName(uint8_t it);
void cone(int x, int y, uint8_t face, int fov, int range, Cone &c, bool walls = true);
uint8_t iatan2(int dy, int dx);
bool solidTile(int tx, int ty);
const char *rankName(uint8_t r);

}  // namespace game
