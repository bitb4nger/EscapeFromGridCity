// The VR rooms. Each room is an 8x8 grid of tiles, written as text:
//   '.'   floor          '1'-'7'  a wall or crate that many levels high
//   'P'   player start   'K'      keycard        'E'  exit pad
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
// of `face`. It sees further than a guard but more narrowly, and a box fools it.
#pragma once
#include <stdint.h>

struct GuardDef { uint8_t n; uint8_t wx[4], wy[4]; uint8_t face; };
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
      "3.22.22."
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
    { "VR-05",                              // the box: open floor, little cover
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
      30 * 50, 3 },
    { "VR-06",                              // the decoy: a sentry on the exit
      "33333333"
      "3P..2..."
      "3...2..."
      "3.2.2.1."
      "3.2....."
      "3.2222.."
      "3.....K."
      "3....2.E",
      2, { { 1, { 6 }, { 7 }, 192 },
           { 4, { 1, 1, 4, 3 }, { 4, 6, 6, 4 } } },
      0, {},
      30 * 50, 4 },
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
      "3...2..."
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
      "3......."
      "3.2.222."
      "3.....K."
      "3.222.2."
      "3......E",
      1, { { 3, { 7, 7, 1 }, { 1, 7, 7 } } },
      0, {},
      30 * 50, 0,
      1, { { 1, 3, 0, 40 } } },
    { "VR-10",                              // two sentries watching each other
      "33333333"
      "3P..2..."
      "3...2.K."
      "3.1.2..."
      "3......."
      "3..2.2.."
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
      "3......."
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
      "3.1..1.E",
      3, { { 2, { 5, 7 }, { 2, 2 } },
           { 2, { 1, 6 }, { 6, 6 } },
           { 1, { 3 }, { 4 }, 0 } },
      2, { { 2, 5, 2, 5 }, { 5, 5, 5, 5 } },
      30 * 75, 0,
      2, { { 1, 4, 0, 30 }, { 7, 6, 128, 40 } } },
};
static const uint8_t ROOM_COUNT = sizeof(ROOMS) / sizeof(ROOMS[0]);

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
