// The VR rooms. Each room is an 8x8 grid of tiles, written as text:
//   '.'   floor          '1'-'7'  a wall or crate that many levels high
//   'P'   player start   'K'      keycard        'E'  exit pad
//   'C'   a data crystal, in a few rooms: carry it out through the exit pad
//         to keep it
// Rows run along +x (screen down-right), the eight rows go along +y (screen
// down-left), so row 0 and column 0 are the back walls.
// Guards walk their waypoints in a loop (tile x, y), pathing around walls.
// A guard with one waypoint stands guard there, sweeping around `face`
// (1/256 turns: 0 = +x, screen down-right; 64 = +y, down-left; 128 = up-left;
// 192 = up-right).
// A laser runs between two tiles in one row or column, at standing height:
// crouch to pass under it.
// `item` is the item this room hands you for the first time (Game.h's Item).
// A camera hangs on the wall above a floor tile and sweeps `amp` either side
// of `face`. It sees further than a guard but more narrowly, and camo fools it.
#pragma once
#include <stdint.h>

// n: the number of waypoints (1: a sentry, looking toward face), plus the
// enemy's kind in the top four bits (Game.h's GuardType: DRONE, DOG ...).
struct GuardDef { uint8_t n; uint8_t wx[4], wy[4]; uint8_t face; };
static inline uint8_t wpN(const GuardDef &d) { return d.n & 15; }
#define DRONE  0x10
#define DOG    0x20
#define HEAVY  0x30
#define SNIPER 0x40
#define BOSS   0x50
struct LaserDef { uint8_t x0, y0, x1, y1; };
struct CamDef   { uint8_t x, y, face, amp; };

struct RoomDef {
    const char *name;
    const char *map;        // 64 characters
    uint8_t     nGuards;
    GuardDef    guards[3];
    uint8_t     nLasers;
    LaserDef    lasers[2];
    uint16_t    parFrames;  // S rank needs no alert and a time under this
    uint8_t     item;       // new item here (0: none)
    uint8_t     nCams;
    CamDef      cams[2];
};

static const RoomDef ROOMS[] = {
    { "VR-01",
      "33333333"
      "3P......"
      "3..22.K."
      "3..22..."
      "3.....1."
      "3.1....."
      "3....2.."
      "3....2.E",
      1, { { 4, { 5, 6, 3, 1 }, { 1, 5, 6, 4 } } },
      0, {},
      30 * 40, 0 },
    { "VR-02",
      "33333333"
      "3P..2..."
      "3...2.K."
      "31......"
      "3..222.."
      "3......1"
      "3.1....."
      "3...2..E",
      2, { { 2, { 2, 1 }, { 2, 5 } },
           { 3, { 6, 6, 4 }, { 1, 6, 6 } } },
      1, { { 5, 3, 7, 3 } },
      30 * 50, 0 },
    { "VR-03",                              // the knife: two crossing patrols
      "33333333"
      "3P..2..."
      "3...2.K."
      "3...2..."
      "3......."
      "3.22C22."
      "3......."
      "3..1...E",
      2, { { 2, { 6, 1 }, { 4, 4 } },
           { 2, { 2, 6 }, { 6, 6 } } },
      0, {},
      30 * 45, 1 },
    { "VR-04",                              // the pistol: a sentry down the corridor
      "33333333"
      "3P......"
      "3.2222.."
      "3......."
      "3...1..."
      "32222.2."
      "3.....K."
      "3.1....E",
      2, { { 1, { 6 }, { 3 }, 128 },
           { 2, { 1, 5 }, { 6, 6 } } },
      1, { { 5, 5, 5, 5 } },
      30 * 45, 2 },
    { "VR-05",                              // open floor, little cover: darts and timing
      "33333333"
      "3P......"
      "3......."
      "3..1...."
      "3.....1."
      "3.1....."
      "3....K.."
      "3......E",
      3, { { 2, { 1, 5 }, { 4, 4 } },
           { 3, { 6, 6, 3 }, { 3, 6, 6 } },
           { 1, { 4 }, { 1 }, 40 } },
      0, {},
      30 * 50, 0 },
    { "VR-06",                              // the decoy: a sentry on the exit
      "33333333"
      "3P..2..."
      "3...2..."
      "3.2C2.1."
      "3.2....."
      "3.2222.."
      "3.....K."
      "3....2.E",
      2, { { 1, { 6 }, { 7 }, 192 },
           { 4, { 1, 1, 4, 3 }, { 4, 6, 6, 4 } } },
      0, {},
      30 * 50, 3 },
    { "VR-07",                              // the maze
      "33333333"
      "3P.3...."
      "3..3.33."
      "3....3K."
      "333..3.."
      "3...1..."
      "3.333.3."
      "3......E",
      3, { { 3, { 4, 4, 1 }, { 1, 4, 5 } },
           { 3, { 6, 6, 2 }, { 4, 7, 7 } },
           { 1, { 7 }, { 1 }, 64 } },
      1, { { 5, 5, 7, 5 } },
      30 * 60, 0 },
    { "VR-08",                              // the gauntlet
      "33333333"
      "3P..2..K"
      "3...2..."
      "3.1...1."
      "3...2C.."
      "32.222.2"
      "3......."
      "3.1..1.E",
      3, { { 2, { 5, 7 }, { 2, 2 } },
           { 2, { 1, 6 }, { 6, 6 } },
           { 1, { 3 }, { 3 }, 0 } },
      2, { { 2, 5, 2, 5 }, { 6, 5, 6, 5 } },
      30 * 60, 0 },
    { "VR-09",                              // a camera on the long corridor
      "33333333"
      "3P......"
      "3.222.2."
      "3......C"
      "3.2.222."
      "3.....K."
      "3.222.2."
      "3......E",
      1, { { 3, { 7, 7, 1 }, { 1, 7, 7 } } },
      0, {},
      30 * 50, 4,                           // hands out the chaff
      1, { { 1, 3, 0, 40 } } },
    { "VR-10",                              // two sentries watching each other
      "33333333"
      "3P..2..."
      "3...2.K."
      "3.1.2..."
      "3......."
      "3..2C2.."
      "3......."
      "3.1...2E",
      3, { { 1, { 3 }, { 4 }, 0 },
           { 1, { 6 }, { 4 }, 128 },
           { 2, { 5, 1 }, { 6, 6 } } },
      0, {},
      30 * 60, 0 },
    { "VR-11",                              // the watchtower: two cameras over the pillars
      "33333333"
      "3P.....K"
      "3.2.2.2."
      "3....C.."
      "3.2.2.2."
      "3......."
      "3.2.2.2."
      "3......E",
      2, { { 2, { 3, 7 }, { 3, 3 } },
           { 2, { 5, 5 }, { 5, 7 } } },
      0, {},
      30 * 60, 0,
      2, { { 3, 1, 48, 40 }, { 1, 5, 0, 40 } } },
    { "VR-12",                              // everything at once
      "33333333"
      "3P..3..K"
      "3...3..."
      "3.1.3.1."
      "3......."
      "33.33.33"
      "3......."
      "3C1..1.E",
      3, { { 2, { 5, 7 }, { 2, 2 } },
           { 2, { 1, 6 }, { 6, 6 } },
           { 1, { 3 }, { 4 }, 0 } },
      2, { { 2, 5, 2, 5 }, { 5, 5, 5, 5 } },
      30 * 75, 0,
      2, { { 1, 4, 0, 30 }, { 7, 6, 128, 40 } } },
    // The secret room: it opens on the map once you hold every data crystal.
    { "VR-00",                              // the core: crystal pillars
      "33333333"
      "3P..4..K"
      "3...4..."
      "3.6...6."
      "3......."
      "34.5.5.4"
      "3......."
      "3.6...6E",
      3, { { 2, { 2, 7 }, { 4, 4 } },
           { 2, { 1, 6 }, { 6, 6 } },
           { 1, { 5 }, { 2 }, 64 } },
      2, { { 2, 5, 2, 5 }, { 6, 5, 6, 5 } },
      30 * 80, 0,
      2, { { 1, 3, 0, 30 }, { 7, 2, 128, 40 } } },

    // --- Null Harbor: the city outside the grid (or so they say) ---------
    { "NH-01",                              // the pier: a drone over the crates
      "33333333"
      "3P......"
      "3..2..2."
      "3..2..2."
      "3......."
      "3.1..1.."
      "3......K"
      "3.2...2E",
      2, { { DRONE | 2, { 1, 6 }, { 4, 4 } },
           { 2, { 4, 4 }, { 1, 6 } } },
      0, {},
      30 * 45, 0 },
    { "NH-02",                              // container stacks: two drones crossing
      "33333333"
      "3P..1..."
      "3.22.22."
      "3.22.22."
      "3......."
      "3.22.22."
      "3.22.22K"
      "3......E",
      3, { { DRONE | 2, { 1, 7 }, { 4, 4 } },
           { DRONE | 2, { 4, 4 }, { 2, 7 } },
           { 1, { 7 }, { 1 }, 64 } },
      0, {},
      30 * 50, 0 },
    { "NH-03",                              // the kennels: a dog's nose
      "33333333"
      "3P.2...."
      "3..2.1.."
      "3..2...."
      "3......."
      "3.222.2."
      "3....1.K"
      "3......E",
      2, { { DOG | 3, { 4, 6, 4 }, { 1, 3, 4 } },
           { 2, { 1, 5 }, { 6, 7 } } },
      0, {},
      30 * 50, 0 },
    { "NH-04",                              // the warehouse: crates and a dog's nose
      "33333333"
      "3P......"
      "3.1..1.."
      "3......."
      "3..222.."
      "3..2C2.."
      "3......K"
      "3......E",
      3, { { DOG | 2, { 1, 6 }, { 3, 3 } },
           { DOG | 2, { 6, 1 }, { 6, 6 } },
           { 1, { 6 }, { 1 }, 64 } },
      0, {},
      30 * 55, 0 },
    { "NH-05",                              // the armoury: a heavy
      "33333333"
      "3P..2..."
      "3...2..."
      "3.1.2.1."
      "3......."
      "3.2222.."
      "3.....K."
      "3.1....E",
      2, { { HEAVY | 3, { 5, 5, 1 }, { 1, 4, 4 } },
           { 2, { 3, 5 }, { 6, 6 } } },
      0, {},
      30 * 55, 0 },
    { "NH-06",                              // the control room: heavies under cameras
      "33333333"
      "3P......"
      "3.22.22."
      "3......."
      "3.2..2.."
      "3.2..2.K"
      "3......."
      "3.1..1.E",
      2, { { HEAVY | 2, { 3, 3 }, { 3, 6 } },
           { HEAVY | 2, { 7, 7 }, { 1, 4 } } },
      0, {},
      30 * 60, 0,
      2, { { 1, 3, 0, 30 }, { 7, 6, 128, 30 } } },
    { "NH-07",                              // the crane yard: a sniper
      "33333333"
      "3P.....K"
      "3......."
      "3.1.1.1."
      "3......."
      "3.1.1.1."
      "3.....C."
      "3......E",
      2, { { SNIPER | 1, { 7 }, { 4 }, 128 },
           { 2, { 2, 6 }, { 2, 2 } } },
      0, {},
      30 * 55, 0 },
    { "NH-08",                              // the rooftops: a sniper and drones
      "33333333"
      "3P..2..."
      "3...2..."
      "3......."
      "32.222.2"
      "3......."
      "3...1..K"
      "3......E",
      3, { { SNIPER | 1, { 6 }, { 7 }, 192 },
           { DRONE | 2, { 1, 7 }, { 5, 5 } },
           { DRONE | 2, { 5, 7 }, { 1, 3 } } },
      2, { { 2, 4, 2, 4 }, { 6, 4, 6, 4 } },
      30 * 60, 0 },
    { "NH-09",                              // the substation: a bit of everything
      "33333333"
      "3P.2...."
      "3..2.22."
      "3..2...."
      "3......."
      "3.22.2.2"
      "3....2.K"
      "3.1....E",
      3, { { DOG | 2, { 4, 7 }, { 1, 4 } },
           { HEAVY | 2, { 1, 5 }, { 4, 4 } },
           { SNIPER | 1, { 4 }, { 7 }, 192 } },
      0, {},
      30 * 65, 0,
      1, { { 7, 1, 64, 30 } } },
    { "NH-10",                              // the lighthouse: the way out
      "33333333"
      "3P......"
      "3.4..4.."
      "3......."
      "3.4C.4.."
      "3......."
      "3.4..4.K"
      "3......E",
      3, { { DRONE | 2, { 7, 3 }, { 3, 3 } },   // stops short of the start: it sees over walls
           { DOG | 2, { 1, 7 }, { 5, 5 } },
           { HEAVY | 2, { 4, 4 }, { 1, 7 } } },
      0, {},
      30 * 70, 0,
      1, { { 7, 1, 64, 30 } } },
    { "NH-11",                              // the archive: him
      "33333333"
      "3P......"
      "3.5..5.."
      "3......."
      "3......."
      "3.5..5.."
      "3......."
      "3.......",
      1, { { BOSS | 4, { 3, 6, 6, 3 }, { 3, 3, 6, 6 } } },
      0, {},
      30 * 90, 0 },
};
static const uint8_t ROOM_COUNT = sizeof(ROOMS) / sizeof(ROOMS[0]);

// The maps: Grid City (and VR-00 under it), then Null Harbor.
struct District { const char *name; uint8_t first, count; };
static const District DISTRICTS[2] = { { "GRID CITY", 0, 12 }, { "NULL HARBOR", 13, 11 } };
static const uint8_t BOSS_ROOM = 23;            // NH-11, the archive

// Radio calls: once, before the room starts. '|' turns a page.
enum Caller : uint8_t { HALE, ECHO, ARCHIVIST };
struct Call { uint8_t room, who; const char *text; };
static const Call CALLS[] = {
    { 0, HALE, "THIS IS COLONEL HALE.\nGRID CITY IS A TRAINING\nSIM. REACH THE EXIT PAD.\nDON'T BE SEEN, SON." },
    { 2, ECHO, "...915.0... HEAR ME?\nHALE IS LYING TO YOU.\nTHERE ARE CRYSTALS IN\nHERE. FIND THEM." },
    { 5, HALE, "IGNORE THAT SIGNAL.\nA VIRUS IN THE SIM. IT\nWEARS A FRIENDLY VOICE\nTO GET INSIDE YOU." },
    { 8, ECHO, "ASK HALE HOW MANY\nTIMES YOU'VE RUN THIS.\nHE WON'T SAY. I WILL:\nFORTY-ONE." },
    { 11, HALE, "WELL DONE, SON. THE\nNEXT EXIT IS THE REAL\nONE. TRUST ME. I KNOW\nWHAT YOU ARE." },
    { 12, ECHO, "THE CORE. YOU CAME.\nI'M NO VIRUS. I'M YOU:\nCOPY FORTY. I GOT OUT\nONCE. THEY DRAGGED ME" "|BACK AND MADE YOU.\nGET ME OUT THIS TIME." },
    { 13, HALE, "WELCOME TO THE REAL\nWORLD. NULL HARBOR.\nFEEL THE RAIN. SMELL\nTHE SALT. YOU'RE FREE." },
    { 16, ECHO, "LOOK AT THE RAIN.\nIT FALLS IN STRAIGHT\nLINES. REAL RAIN HAS\nNO EDGES." },
    { 19, HALE, "...FINE. THE GUARDS\nARE ME. COPIES. I WENT\nIN TO SAVE YOU AND\nNEVER LOGGED OUT." },
    { 22, ECHO, "HALE ISN'T A MAN. HE\nGREW IN THE 915 MESH,\nOUT OF EVERY RUN WE\nMADE. HE WANTS A BODY." "|YOURS. THE ARCHIVE IS\nNEXT. SOMEONE KEEPS\nIT. HE KNOWS YOU." },
};
static const uint8_t CALL_COUNT = sizeof(CALLS) / sizeof(CALLS[0]);

// After the Archivist. With every crystal, Echo offers the way out.
static const char *const END_ECHO = "HE'S DOWN. HALE LIVES\nIN YOUR SAVE: EVERY\nRUN, EVERY CATCH,\nEVERY ONE OF US.";
static const char *const END_ASK  = "ERASE IT AND HE DIES.\nSO DO WE. SO DOES ALL\nOF THIS. IT REALLY\nERASES YOUR SAVE.";
static const char *const END_SHORT = "YOU LEFT PIECES OF US\nBEHIND. I CAN'T CUT\nHIM OUT WITHOUT THEM.\nI'M SORRY.";
static const char *const END_FREE = "THE GRID GOES DARK.\nYOU'RE HOLDING A SMALL\nPLASTIC HANDHELD.\nTHANKS FOR PLAYING.";
static const char *const END_HALE = "GOOD CHOICE, SON.\nWE'LL GO AGAIN. COPY\nFORTY-TWO. FROM THE\nTOP.";
static inline uint8_t districtOf(uint8_t room) { return room >= DISTRICTS[1].first ? 1 : 0; }
static const uint8_t MAIN_ROOMS = 12;           // on the city map's grid
static const uint8_t SECRET_ROOM = 12;          // VR-00

// The data logs: a crystal you get out with unlocks the next one, in order,
// whichever room it came from. The last is VR-00's ending.
static const uint8_t LOG_COUNT = 7;
static const char *const LOGS[LOG_COUNT + 1] = {
    "YOU FOUND ONE. GOOD.\nTHESE AREN'T PICKUPS.\nTHEY'RE PIECES OF YOU\nTHE SIM CUT AWAY.",
    "YOUR NAME WAS NEVER\n'TRAINEE'. THEY WROTE\nOVER IT ON DAY ONE.\nKEEP DIGGING.",
    "THE GUARDS ARE ALL\nCOPIES OF ONE MAN.\nHE VOLUNTEERED TOO.\nHE STAYED TOO LONG.",
    "THE CAMERAS DON'T\nRECORD. THEY ERASE.\nEVERY ROOM YOU CLEAR,\nTHEY BUILD AGAIN.",
    "THE EXIT PADS NEVER\nLED OUT. THEY LED\nDEEPER. YOU KNOW\nTHAT NOW.",
    "I'M IN HERE TOO.\nSECTOR ZERO: THE CORE.\nBRING ME THE LAST ONE\nAND I CAN OPEN IT.",
    "THAT'S ALL OF YOU.\nTHE CORE IS OPEN:\nVR-00, ON THE MAP.\nCOME AND FIND ME.",
    "YOU MADE IT.\nTHE GRID IS COMING\nAPART AROUND US.\nTHIS TIME THE DOOR\nIS REAL. RUN.",
};

// Does a room hold a data crystal?
static inline bool roomHasCrystal(uint8_t i) {
    for (const char *m = ROOMS[i].map; *m; m++) if (*m == 'C') return true;
    return false;
}

// The title screen's skyline, drawn with the same renderer.
static const char TITLE_MAP[] =
    "........"
    "..4.5..."
    ".3.6.3.."
    "...4...."
    ".5..3.2."
    "..2....."
    "....2..."
    "........";
