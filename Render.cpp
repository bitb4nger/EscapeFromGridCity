// Drawing. The room is an isometric view: at 1x a tile is a 16x8 diamond, the
// 8x8 floor spans the screen's width, a height level is 8 px. In play the
// camera is zoomed to 2x and follows the player; an alert eases it out to 1x
// (the whole room) and back in once it is over. Walls are drawn
// back to front by diagonal (x + y), with each actor drawn right after its
// own tile's diagonal, so nearer walls cover it (the painter's algorithm, no
// depth buffer). Then every actor is drawn again as a dotted outline: on top
// of a visible actor that changes nothing, and behind a wall it is the x-ray.
#include <CHGame.h>
#include "config.h"
#include "Game.h"
#include "Render.h"
#include "Rooms.h"
#include "Sprites.h"
#include <string.h>

using namespace game;

const uint16_t PALETTE[16] = {
    0x001, 0x044, 0x5FF, 0x145, 0x034, 0x023, 0x5F8, 0x163,
    0xF35, 0x613, 0xFC3, 0xC6F, 0xEEF, 0x556, 0xF23, 0x3B5,
};

// Null Harbor's wireframe is amber: grid, edges, tops, left and right faces.
static const uint16_t HARBOUR[5] = { 0x320, 0xFA3, 0x431, 0x320, 0x210 };
void districtPalette(uint8_t d) {
    for (int k = 0; k < 5; k++) pal::setFx(C_GRID + k, d ? HARBOUR[k] : PALETTE[C_GRID + k]);
}
uint16_t districtGrid(uint8_t d) { return d ? HARBOUR[0] : PALETTE[C_GRID]; }

static const int LEVEL = 8;         // px per height level (at 1x)
static int OX16 = 64 * 16;          // the floor's back corner on screen, in 1/16 px
static int OY16 = 36 * 16;
static int Z = 16;                  // zoom, in 1/16: 16 is 1x, 32 is 2x

// World (1/256 tile) to screen, in 1/16 px and in px. z is in px at 1x.
static inline int sx16(int x, int y)        { return OX16 + (((x - y) * Z) >> 5); }
static inline int sy16(int x, int y, int z) { return OY16 + (((x + y) * Z) >> 6) - z * Z; }
static inline int zs(int px)                { return (px * Z) >> 4; }    // a 1x length at this zoom
static inline bool big()                    { return Z >= 24; }         // the 2x sprites
static inline int SX(int x, int y)          { return sx16(x, y) >> 4; }
static inline int SY(int x, int y, int z = 0) { return sy16(x, y, z) >> 4; }

// ---------------------------------------------------------------------------
// Characters

// Character sprites (Sprites.h, from tools/sprites.py). Each pixel is a role
// (outline, fill, highlight, accent) that the actor's remap colours. The feet
// are on the bottom row at the middle column. X-ray mode draws only the
// outline, every other pixel: over a visible actor it changes nothing, behind
// a wall it shows a dotted silhouette.
static const uint8_t REMAP_P[5] = { 0, C_PLAYER, C_PLAYER_DK, C_WHITE, C_PLAYER };
static const uint8_t REMAP_G[5] = { 0, C_GUARD, C_GUARD_DK, C_YELLOW, C_GRAY };
static const uint8_t REMAP_ICON[5] = { 0, C_WHITE, C_GRAY, C_EDGE, C_ALERT };
static const uint8_t *const ICONS[IT_COUNT] = { SPR_I_HANDS, SPR_I_KNIFE, SPR_I_PISTOL, SPR_I_DECOY,
                                                SPR_I_CHAFF, SPR_I_CAMO };

// The 2x sheet's colours: roles 5 shade, 6 dark detail, 7 white, 8 laser,
// 9 and 10 unused.
static const uint8_t REMAP2_P[11] = { 0, C_PLAYER, C_EXIT, C_WHITE, C_EDGE, C_PLAYER_DK, C_RIGHT, C_WHITE, C_ALERT, C_EXIT, C_PLAYER };
static const uint8_t REMAP2_G[11] = { 0, C_GUARD, C_GUARD_DK, C_YELLOW, C_GRAY, C_RIGHT, C_RIGHT, C_WHITE, C_ALERT, 0, 0 };
static uint32_t drawFrame;          // the frame being drawn, for idle animations

static void sprite(const uint8_t *spr, int x, int y, bool flip, const uint8_t *remap, bool xray) {
    int w = spr[0], h = spr[1], stride = (w + 1) >> 1;
    int x0 = x - w / 2, y0 = y - h + 1;
    const uint8_t *row = spr + 2;
    for (int r = 0; r < h; r++, row += stride) {
        int py = y0 + r;
        for (int c = 0; c < w; c++) {
            uint8_t role = (row[c >> 1] >> ((c & 1) * 4)) & 15;
            if (!role) continue;
            int px = flip ? x0 + w - 1 - c : x0 + c;
            if (xray && (role != 1 || ((px + py) & 1))) continue;
            gfx_pixel(px, py, remap[role]);
        }
    }
}

// Which way a facing looks on screen: toward the viewer or away, and left
// (mirrored) or right.
static void view(uint8_t face, bool &front, bool &flip) {
    int cs = fx::icos(face), sn = fx::isin(face);
    front = cs + sn > 0;
    flip = cs - sn < 0;
}

static const uint8_t *const P_WALK[2][4] = {
    { SPR_P_BACK,  SPR_P_BACK_W1,  SPR_P_BACK,  SPR_P_BACK_W2 },
    { SPR_P_FRONT, SPR_P_FRONT_W1, SPR_P_FRONT, SPR_P_FRONT_W2 } };
static const uint8_t *const G_WALK[2][4] = {
    { SPR_G_BACK,  SPR_G_BACK_W1,  SPR_G_BACK,  SPR_G_BACK_W2 },
    { SPR_G_FRONT, SPR_G_FRONT_W1, SPR_G_FRONT, SPR_G_FRONT_W2 } };
static const uint8_t *const P2_WALK[2][4] = {
    { SPR2_P_BACK,  SPR2_P_BACK_W1,  SPR2_P_BACK,  SPR2_P_BACK_W2 },
    { SPR2_P_FRONT, SPR2_P_FRONT_W1, SPR2_P_FRONT, SPR2_P_FRONT_W2 } };
static const uint8_t *const P2_SNEAK[4] = { SPR2_P_CROUCH, SPR2_P_CROUCH_W1, SPR2_P_CROUCH, SPR2_P_CROUCH_W2 };
static const uint8_t *const G2_WALK[2][4] = {
    { SPR2_G_BACK,  SPR2_G_BACK_W1,  SPR2_G_BACK,  SPR2_G_BACK_W2 },
    { SPR2_G_FRONT, SPR2_G_FRONT_W1, SPR2_G_FRONT, SPR2_G_FRONT_W2 } };

// ---------------------------------------------------------------------------
// Pieces of the room

// Lines are clipped to the play area (x 0..127, y 8..119) before they are
// stepped, so the parts of a zoomed room that are off screen cost nothing.
// Cohen-Sutherland. dots: every other pixel, on the x-ray's checker.
static const int CX0 = 0, CX1 = 127, CY0 = 8, CY1 = 119;
static inline int outcode(int x, int y) {
    return (x < CX0 ? 1 : x > CX1 ? 2 : 0) | (y < CY0 ? 4 : y > CY1 ? 8 : 0);
}
static void cline(int x0, int y0, int x1, int y1, uint8_t c, bool dots = false) {
    int a = outcode(x0, y0), b = outcode(x1, y1);
    while (a | b) {
        if (a & b) return;
        int o = a ? a : b, x, y;
        if (o & 8)      { x = x0 + (x1 - x0) * (CY1 - y0) / (y1 - y0); y = CY1; }
        else if (o & 4) { x = x0 + (x1 - x0) * (CY0 - y0) / (y1 - y0); y = CY0; }
        else if (o & 2) { y = y0 + (y1 - y0) * (CX1 - x0) / (x1 - x0); x = CX1; }
        else            { y = y0 + (y1 - y0) * (CX0 - x0) / (x1 - x0); x = CX0; }
        if (o == a) { x0 = x; y0 = y; a = outcode(x0, y0); }
        else        { x1 = x; y1 = y; b = outcode(x1, y1); }
    }
    if (!dots) { gfx_line(x0, y0, x1, y1, c); return; }
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y1 - y0 : y0 - y1;
    int sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, err = dx - dy;
    for (;;) {
        if (!((x0 + y0) & 1)) gfx_pixel(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        int e2 = err << 1;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

static uint8_t hAt(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= N || ty >= N) return 0;
    return S.h[ty][tx];
}

static void grid() {
    for (int i = 0; i <= N; i++) {
        int a = i * TILE;
        cline(SX(a, 0), SY(a, 0), SX(a, 2048), SY(a, 2048), C_GRID);
        cline(SX(0, a), SY(0, a), SX(2048, a), SY(2048, a), C_GRID);
    }
}

static void quad(int x0, int y0, int z0, int x1, int y1, int z1,
                 int x2, int y2, int z2, int x3, int y3, int z3, uint8_t c) {
    int16_t p[8] = { (int16_t)sx16(x0, y0), (int16_t)sy16(x0, y0, z0),
                     (int16_t)sx16(x1, y1), (int16_t)sy16(x1, y1, z1),
                     (int16_t)sx16(x2, y2), (int16_t)sy16(x2, y2, z2),
                     (int16_t)sx16(x3, y3), (int16_t)sy16(x3, y3, z3) };
    fillConvex(p, 4, c);
}

static void edge(int x0, int y0, int z0, int x1, int y1, int z1) {
    cline(SX(x0, y0), SY(x0, y0, z0), SX(x1, y1), SY(x1, y1, z1), C_EDGE);
}

static void dedge(int x0, int y0, int z0, int x1, int y1, int z1) {
    cline(SX(x0, y0), SY(x0, y0, z0), SX(x1, y1), SY(x1, y1, z1), C_EDGE, true);
}

// A wall column standing between the camera and the player is drawn as a
// dotted wireframe with nothing filled, so you can see yourself behind it.
// In front means a later diagonal; it must overlap the player's sprite
// across the screen and rise above the player's feet.
static bool ghostly(int tx, int ty) {
    const Player &p = S.p;
    if (tx + ty <= (p.x >> 8) + (p.y >> 8)) return false;
    // Across the screen, 1/16 px: the block is a diamond TILE wide; it has to
    // reach at least 3 px into the sprite's middle to count.
    int d = (((p.x - p.y) - (tx - ty) * TILE) * Z) >> 5;
    int a = (d < 0 ? -d : d) - zs(3) * 16;      // nearest sprite column to the block's middle
    int half = (TILE * Z) >> 5;
    if (a >= half) return false;
    if (a < 0) a = 0;
    // The top face's silhouette there (it slopes 1 in 2 from the back corner)
    // must rise above the player's feet.
    int top = sy16(tx * TILE, ty * TILE, S.h[ty][tx] * LEVEL) + a / 2;
    return top < sy16(p.x, p.y, 0) - 32;
}

// Is a wall column wholly outside the play area? (Its screen box: the left
// and right corners across, the top's back corner to the floor's front corner.)
static bool offScreen(int tx, int ty) {
    int X0 = tx * TILE, Y0 = ty * TILE;
    if (SX(X0, Y0 + TILE) > CX1 || SX(X0 + TILE, Y0) < CX0) return true;
    return SY(X0, Y0, S.h[ty][tx] * LEVEL) > CY1 || SY(X0 + TILE, Y0 + TILE) < CY0;
}

static void ghostBlock(int tx, int ty) {
    int top = S.h[ty][tx] * LEVEL;
    int X0 = tx * TILE, X1 = X0 + TILE, Y0 = ty * TILE, Y1 = Y0 + TILE;
    dedge(X0, Y0, top, X1, Y0, top);
    dedge(X1, Y0, top, X1, Y1, top);
    dedge(X1, Y1, top, X0, Y1, top);
    dedge(X0, Y1, top, X0, Y0, top);
    // Its footprint on the floor is solid, so you can see where it stands.
    edge(X0, Y0, 0, X1, Y0, 0);
    edge(X1, Y0, 0, X1, Y1, 0);
    edge(X1, Y1, 0, X0, Y1, 0);
    edge(X0, Y1, 0, X0, Y0, 0);
    dedge(X0, Y1, 0, X0, Y1, top);
    dedge(X1, Y1, 0, X1, Y1, top);
    dedge(X1, Y0, 0, X1, Y0, top);
}

// One wall column. Faces and edges that another wall of the same height or
// taller would cover are left out, so a run of tiles reads as one wall.
static void block(int tx, int ty) {
    int hh = S.h[ty][tx];
    int top = hh * LEVEL;
    int X0 = tx * TILE, X1 = X0 + TILE, Y0 = ty * TILE, Y1 = Y0 + TILE;
    int hl = hAt(tx, ty + 1), hr = hAt(tx + 1, ty);    // the neighbours in front
    bool left = hl < hh, right = hr < hh;
    int zl = hl * LEVEL, zr = hr * LEVEL;

    quad(X0, Y0, top, X1, Y0, top, X1, Y1, top, X0, Y1, top, C_TOP);
    if (left)  quad(X0, Y1, top, X1, Y1, top, X1, Y1, zl, X0, Y1, zl, C_LEFT);
    if (right) quad(X1, Y1, top, X1, Y0, top, X1, Y0, zr, X1, Y1, zr, C_RIGHT);

    if (hAt(tx, ty - 1) < hh) edge(X0, Y0, top, X1, Y0, top);
    if (hAt(tx - 1, ty) < hh) edge(X0, Y0, top, X0, Y1, top);
    if (left)  { edge(X0, Y1, top, X1, Y1, top); edge(X0, Y1, zl, X1, Y1, zl); }
    if (right) { edge(X1, Y0, top, X1, Y1, top); edge(X1, Y0, zr, X1, Y1, zr); }
    if (left && hAt(tx - 1, ty) < hh) edge(X0, Y1, top, X0, Y1, zl);
    if (right && hAt(tx, ty - 1) < hh) edge(X1, Y0, top, X1, Y0, zr);
    if (left && right) edge(X1, Y1, top, X1, Y1, zl < zr ? zl : zr);
}

static void exitPad(uint32_t frame) {
    int X = S.exitX * TILE, Y = S.exitY * TILE;
    int16_t p[8];
    for (int i = 0; i < 4; i++) {                      // the middles of an inset square's sides
        static const uint8_t D[4] = { 128, 224, 128, 32 };
        int px = X + D[i], py = Y + D[(i + 3) & 3];
        p[i * 2] = (int16_t)sx16(px, py); p[i * 2 + 1] = (int16_t)sy16(px, py, 0);
    }
    uint8_t c = S.hasCard ? C_EXIT : C_GRAY;
    fillConvex(p, 4, c, (frame >> 3) & 1);
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) & 3;
        gfx_line(p[i * 2] >> 4, p[i * 2 + 1] >> 4, p[j * 2] >> 4, p[j * 2 + 1] >> 4, c);
    }
}

// Drawn in depth order with the walls; xray: its outline, dotted, on top of
// everything, for when a wall in front hides it.
static void keycard(uint32_t frame, bool xray) {
    if (S.hasCard) return;
    int X = S.cardX * TILE + 128, Y = S.cardY * TILE + 128;
    int z = 4 + (fx::isin((int)frame * 8) * 2 / 256);
    int x = SX(X, Y), y = SY(X, Y, z);
    int k = zs(3);
    if (xray) {
        for (int i = -1; i < 2; i += 2) {              // the diamond's top edges, then its bottom ones
            cline(x - k, y, x, y + i * k, C_YELLOW, true);
            cline(x, y + i * k, x + k, y, C_YELLOW, true);
        }
        return;
    }
    gfx_hline(x - k / 3, SY(X, Y) + 1, 2 * (k / 3) + 1, C_GRID);   // its shadow
    if (S.room == BOSS_ROOM) { sprite(ICONS[S.ammo[IT_CHAFF] ? IT_PISTOL : IT_CHAFF], x, y + 3, false, REMAP_ICON, false); return; }   // his dropped pack
    int16_t p[8] = { (int16_t)(x * 16), (int16_t)((y - k) * 16), (int16_t)((x + k) * 16), (int16_t)(y * 16),
                     (int16_t)(x * 16), (int16_t)((y + k) * 16), (int16_t)((x - k) * 16), (int16_t)(y * 16) };
    fillConvex(p, 4, C_YELLOW);
}

static void lasers(uint32_t frame) {
    for (int i = 0; i < S.nl; i++) {
        int x0 = S.lx0[i] * TILE + 128, y0 = S.ly0[i] * TILE + 128;
        int x1 = S.lx1[i] * TILE + 128, y1 = S.ly1[i] * TILE + 128;
        // The posts stand on the tiles' outer edges.
        int ex = (x1 > x0) ? 110 : (x1 < x0) ? -110 : 0;
        int ey = (y1 > y0) ? 110 : (y1 < y0) ? -110 : 0;
        x0 -= ex; y0 -= ey; x1 += ex; y1 += ey;
        gfx_line(SX(x0, y0), SY(x0, y0), SX(x0, y0), SY(x0, y0, 8), C_GRAY);
        gfx_line(SX(x1, y1), SY(x1, y1), SX(x1, y1), SY(x1, y1, 8), C_GRAY);
        if ((frame & 7) != 0 && !S.chaffTimer) {               // chaff jams them
            gfx_line(SX(x0, y0), SY(x0, y0, 7), SX(x1, y1), SY(x1, y1, 7), C_ALERT);
            gfx_line(SX(x0, y0), SY(x0, y0, 6), SX(x1, y1), SY(x1, y1, 6), C_GUARD);
        }
    }
}

static void fan(int x, int y, const Cone &c, uint8_t col) {
    int16_t gx = (int16_t)sx16(x, y), gy = (int16_t)sy16(x, y, 0);
    for (int k = 0; k < RAYS - 1; k++) {
        int16_t t[6] = { gx, gy,
                         (int16_t)sx16(c.x[k], c.y[k]), (int16_t)sy16(c.x[k], c.y[k], 0),
                         (int16_t)sx16(c.x[k + 1], c.y[k + 1]), (int16_t)sy16(c.x[k + 1], c.y[k + 1], 0) };
        fillConvex(t, 3, col, 0);
        cline(t[2] >> 4, t[3] >> 4, t[4] >> 4, t[5] >> 4, col);
    }
}

static void cones() {
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        if (g.st == KO) continue;
        if (g.type == GT_DRONE && S.chaffTimer) continue;   // jammed
        int range, fov;
        guardSight(g.type, range, fov);
        Cone c;
        cone(g.x, g.y, g.face, fov, range, c, g.type != GT_DRONE);
        if (g.type == GT_BOSS && g.mark) continue;        // between pillars, he sees nothing
        fan(g.x, g.y, c, g.st == CHASE || g.sees ? C_ALERT : g.type == GT_BOSS ? C_PURPLE : C_YELLOW);
        if (g.type == GT_SNIPER) {               // his laser sight: a red dot where the middle ray ends
            int m = RAYS / 2;
            gfx_fillRect(SX(c.x[m], c.y[m]) - 1, SY(c.x[m], c.y[m]) - 1, 2, 2, C_ALERT);
        }
    }
    for (int i = 0; i < S.nc && !S.chaffTimer; i++) {      // chaff: no camera sees anything
        Cone c;
        cone(S.camX[i], S.camY[i], S.camFace[i], CAM_FOV, CAM_VIEW, c);
        fan(S.camX[i], S.camY[i], c, S.camSees[i] ? C_ALERT : C_PURPLE);
    }
}

// A camera on the wall above its tile: a little housing with a lens that
// looks where it points, and a red light while it sees you.
static void cameras(uint32_t frame) {
    for (int i = 0; i < S.nc; i++) {
        int x = SX(S.camX[i], S.camY[i]), y = SY(S.camX[i], S.camY[i], 20);
        int cs = fx::icos(S.camFace[i]), sn = fx::isin(S.camFace[i]);
        int lx = x + (cs - sn) * zs(3) / 362, ly = y + (cs + sn) * zs(3) / 724;
        int r = zs(2);
        gfx_line(x, y - zs(3), x, y + zs(3), C_GRAY);         // the bracket
        gfx_fillRect(x - r, y - r, 2 * r + 1, 2 * r, C_PURPLE);
        gfx_rect(x - r, y - r, 2 * r + 1, 2 * r, C_WHITE);
        if (S.chaffTimer) {                                     // jammed: static on the housing
            uint32_t h = (frame * 2654435761u) ^ (i * 40503u);
            gfx_pixel(x - r + (h & 3), y - r + ((h >> 2) & 1), C_WHITE);
            gfx_pixel(x + r - ((h >> 4) & 3), y + ((h >> 6) & 1) - 1, C_GRAY);
        } else gfx_pixel(lx, ly, S.camSees[i] && (frame & 4) ? C_ALERT : C_WHITE);
    }
}

// Null Harbor: rain, falling in wireframe.
static void rain(uint32_t frame) {
    if (S.room < DISTRICTS[1].first) return;
    for (int i = 0; i < 18; i++) {
        uint32_t h = (uint32_t)(i + 7) * 2246822519u;
        int x = (int)(h % 140) - 6, y = 8 + (int)(((h >> 9) % 112 + frame * 4) % 112);
        x -= (int)((frame * 2 + (h >> 20)) % 8);
        cline(x, y, x - 2, y + 4, C_GRAY);
    }
}

// Chaff in the air: silver flecks drifting down over the room.
static void chaff(uint32_t frame) {
    if (!S.chaffTimer) return;
    int n = S.chaffTimer > 30 ? 28 : S.chaffTimer;          // it thins out at the end
    for (int i = 0; i < n; i++) {
        uint32_t h = (uint32_t)i * 2654435761u;
        int x = (int)(h % 128), y = 8 + (int)(((h >> 8) % 112 + frame * (1 + (i & 1))) % 112);
        gfx_pixel(x, y, ((i + frame) & 3) ? C_GRAY : C_WHITE);
    }
}

static void drawPlayer(bool xray) {
    const Player &p = S.p;
    int x = SX(p.x, p.y), y = SY(p.x, p.y);
    bool front, flip;
    view(p.face, front, flip);
    // Camo working: only a shimmer of your outline, every other pixel. Sneaking
    // (cameras and drones only), it flickers: guards can see you.
    if ((S.camo == CAMO_STILL || (S.camo == CAMO_SNEAK && (drawFrame & 4)))) xray = true;
    if (!xray) gfx_hline(x - zs(3), y + 1, 2 * zs(3) + 1, C_GRID);   // contact shadow
    int cycle = p.moving ? (p.step >> 2) & 3 : 0;
    if (big()) {
        const uint8_t *spr;
        if (p.crouch)                  spr = front ? P2_SNEAK[cycle] : SPR2_P_CROUCH_B;
        else if (S.swishTimer && front) spr = SPR2_P_KNIFE;
        else if (S.aiming && front)    spr = SPR2_P_AIM;
        else if (S.carry >= 0 && !front) spr = (cycle & 2) ? SPR2_P_DRAG_W2 : SPR2_P_DRAG_W1;
        else                           spr = P2_WALK[front][cycle];
        sprite(spr, x, y, flip, REMAP2_P, xray);
        return;
    }
    const uint8_t *spr = p.crouch ? (front ? SPR_P_CROUCH : SPR_P_CROUCH_B)
                                  : P_WALK[front][cycle];
    sprite(spr, x, y, flip, REMAP_P, xray);
}

// Null Harbor's kinds: heavies in white armour, snipers with a purple
// stripe and a red scope; anything knocked down goes grey.
static const uint8_t REMAP_H[5] = { 0, C_WHITE, C_GRAY, C_ALERT, C_GUARD };
static const uint8_t REMAP_S[5] = { 0, C_GUARD, C_GUARD_DK, C_ALERT, C_PURPLE };
static const uint8_t REMAP2_H[11] = { 0, C_WHITE, C_GRAY, C_ALERT, C_GUARD, C_RIGHT, C_RIGHT, C_WHITE, C_ALERT, 0, 0 };
static const uint8_t REMAP2_S[11] = { 0, C_GUARD, C_GUARD_DK, C_ALERT, C_PURPLE, C_RIGHT, C_RIGHT, C_WHITE, C_ALERT, 0, 0 };
static const uint8_t REMAP_B[5] = { 0, C_PURPLE, C_WHITE, C_ALERT, C_PURPLE };
static const uint8_t REMAP2_B[11] = { 0, C_PURPLE, C_WHITE, C_ALERT, C_PURPLE, C_GRAY, C_PURPLE, C_WHITE, C_ALERT, 0, 0 };
static const uint8_t REMAP_WRECK[11] = { 0, C_GRAY, C_RIGHT, C_GRAY, C_GRAY, C_RIGHT, C_RIGHT, C_GRAY, C_GRAY, 0, 0 };

static void drawGuard(const Guard &g, bool xray) {
    int x = SX(g.x, g.y), y = SY(g.x, g.y);
    bool ko = g.st == KO;
    bool front, flip;
    view(g.face, front, flip);
    if (g.type == GT_DRONE) {                   // hovering, its shadow on the floor; down, a wreck
        const uint8_t *spr = big() ? SPR2_DRONE : SPR_DRONE;
        if (ko) { sprite(spr, x, y, false, REMAP_WRECK, xray); return; }
        if (!xray) gfx_hline(x - zs(2), y + 1, 2 * zs(2) + 1, C_GRID);
        sprite(spr, x, y - zs(13) - (((g.x + g.y) >> 6) & 1), false, big() ? REMAP2_G : REMAP_G, xray);
        return;
    }
    if (g.type == GT_DOG) {                     // side on, facing the way it runs
        bool step = (g.st != KO && g.st != LOOK) && (((g.x + g.y) >> 5) & 1);
        const uint8_t *spr = big() ? (step ? SPR2_DOG_W : SPR2_DOG) : (step ? SPR_DOG_W : SPR_DOG);
        if (!xray && !ko) gfx_hline(x - zs(4), y + 1, 2 * zs(4) + 1, C_GRID);
        sprite(spr, x, y, flip, ko ? REMAP_WRECK : big() ? REMAP2_G : REMAP_G, xray);
        return;
    }
    const uint8_t *r1 = g.type == GT_HEAVY ? REMAP_H : g.type == GT_SNIPER ? REMAP_S : g.type == GT_BOSS ? REMAP_B : REMAP_G;
    const uint8_t *r2 = g.type == GT_HEAVY ? REMAP2_H : g.type == GT_SNIPER ? REMAP2_S : g.type == GT_BOSS ? REMAP2_B : REMAP2_G;
    if (g.type == GT_BOSS && g.mark) xray = true;    // blinking from pillar to pillar
    if (ko) {
        if (big()) sprite(SPR2_G_KO, x, y, false, r2, xray);
        else       sprite(SPR_G_KO, x, y, false, r1, xray);
        return;
    }
    if (!xray) gfx_hline(x - zs(3), y + 1, 2 * zs(3) + 1, C_GRID);
    bool walking = g.st == PATROL || g.st == INVESTIGATE || (g.st == CHASE && !g.timer);
    int cycle = walking ? ((g.x + g.y) >> 5) & 3 : 0;
    if (big()) {
        // Standing at a corner, he turns his head now and then.
        const uint8_t *spr = (g.st == LOOK && front && (g.timer & 32)) ? SPR2_G_LOOK : G2_WALK[front][cycle];
        sprite(spr, x, y, flip, r2, xray);
        return;
    }
    sprite(G_WALK[front][cycle], x, y, flip, r1, xray);
}

// ---------------------------------------------------------------------------
// Data crystals: a spinning wireframe octahedron. (x, y) is its middle in px,
// r the half-width of its waist, hgt how far its points stand above and
// below. clip: clip to the play area (in a room; not on other screens).
static void crystal(int x, int y, int r, int hgt, uint32_t frame, bool dots, bool clip) {
    uint8_t spin = (uint8_t)(frame * 5);
    int ex[4], ey[4];
    for (int k = 0; k < 4; k++) {
        uint8_t a = (uint8_t)(spin + k * 64);
        ex[k] = x + fx::icos(a) * r / 256;
        ey[k] = y + fx::isin(a) * r / 640;              // the waist, foreshortened
    }
    uint8_t c1 = dots ? C_PURPLE : ((frame >> 2) % 3 == 0 ? C_WHITE : C_EDGE);
    int ty = y - hgt, by = y + hgt * 3 / 4;
    for (int k = 0; k < 4; k++) {
        int n = (k + 1) & 3;
        if (clip) {
            cline(x, ty, ex[k], ey[k], c1, dots);
            cline(x, by, ex[k], ey[k], C_PURPLE, dots);
            cline(ex[k], ey[k], ex[n], ey[n], C_PURPLE, dots);
        } else {
            gfx_line(x, ty, ex[k], ey[k], c1);
            gfx_line(x, by, ex[k], ey[k], C_PURPLE);
            gfx_line(ex[k], ey[k], ex[n], ey[n], C_PURPLE);
        }
    }
    if (!dots) {                                        // a glint going round it
        uint8_t a = (uint8_t)(frame * 9);
        gfx_pixel(x + fx::icos(a) * (r + 3) / 256, y - hgt / 2 + fx::isin(a) * (r + 2) / 512, C_WHITE);
    }
}

// A crystal's shadow on the grid: a flat diamond of purple scanlines that
// grows as the crystal bobs down. Now and then the signal breaks up: the
// lines tear sideways over red fringes, and the middle one runs out in cyan.
static void crystalShadow(int x, int y, int r, uint32_t frame) {
    uint32_t h = (frame >> 1) * 2654435761u;
    bool glitch = (h >> 28) < 3;                        // about 3 in 16
    for (int dy = 1 - r / 2; dy < r / 2; dy += 2) {
        int a = abs(dy), w = r - 2 * a, sx = x - w;
        if (glitch) {
            sx += (int)((h >> ((dy & 7) * 3)) & 3) - 1;
            gfx_hline(sx - 1, y + dy, 2 * w + 3 + (a > 1 ? 0 : (h >> 4) & 7), a > 1 ? C_ALERT : C_EDGE);
        }
        gfx_hline(sx, y + dy, 2 * w + 1, C_PURPLE);
    }
}

static void roomCrystal(uint32_t frame, bool xray) {
    if (S.crystX == 0xFF || S.hasCrystal) return;
    int X = S.crystX * TILE + 128, Y = S.crystY * TILE + 128;
    int bob = ((frame >> 3) & 3) == 3 ? 1 : ((frame >> 3) & 3);
    int x = SX(X, Y), y = SY(X, Y, 11 + bob);
    if (!xray) crystalShadow(x, SY(X, Y), zs(4) - bob, frame);
    crystal(x, y, zs(3), zs(5), frame, xray, true);
}

// A crystal mark for the HUD and the map: filled (yours), hollow, or flashing.
static void crystalMark(int x, int y, uint8_t edge, uint8_t fill) {
    if (fill) {
        gfx_vline(x, y - 3, 7, fill);
        gfx_vline(x - 1, y - 2, 5, fill); gfx_vline(x + 1, y - 2, 5, fill);
    }
    gfx_line(x, y - 3, x + 2, y, edge); gfx_line(x + 2, y, x, y + 3, edge);
    gfx_line(x, y + 3, x - 2, y, edge); gfx_line(x - 2, y, x, y - 3, edge);
}

// Guards the zoomed camera can't see get an arrow on the screen's edge,
// pointing at them. It flashes while he can see you or is hunting you.
static void edgeArrows(uint32_t frame) {
    if (!big()) return;
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        if (g.st == KO) continue;
        int x = SX(g.x, g.y), y = SY(g.x, g.y) - 10;
        if (x >= 0 && x < 128 && y >= 8 && y < 120) continue;
        int dx = x - 64, dy = y - 64;
        // Scale (dx, dy) onto the play area's border (x 4..123, y 12..115).
        int kx = dx ? (dx > 0 ? 59 * 256 / dx : -60 * 256 / dx) : 1 << 20;
        int ky = dy ? (dy > 0 ? 51 * 256 / dy : -52 * 256 / dy) : 1 << 20;
        int k = kx < ky ? kx : ky;
        int ax = 64 + dx * k / 256, ay = 64 + dy * k / 256;
        // A triangle pointing along (dx, dy): its tip 4 px out, base 3 px either side.
        int adx = dx < 0 ? -dx : dx, ady = dy < 0 ? -dy : dy;
        int len = adx > ady ? adx + ady / 2 : ady + adx / 2;   // near enough to the length
        if (!len) continue;
        int ux = dx * 16 / len, uy = dy * 16 / len;          // unit vector, in 1/16
        int16_t t[6] = { (int16_t)(ax * 16 + ux * 4), (int16_t)(ay * 16 + uy * 4),
                         (int16_t)(ax * 16 - ux * 2 - uy * 3), (int16_t)(ay * 16 - uy * 2 + ux * 3),
                         (int16_t)(ax * 16 - ux * 2 + uy * 3), (int16_t)(ay * 16 - uy * 2 - ux * 3) };
        bool hot = g.sees || g.st == CHASE || g.st == INVESTIGATE;
        uint8_t c = hot ? ((frame & 4) ? C_ALERT : C_YELLOW) : C_GUARD;
        fillConvex(t, 3, c);
    }
}

static void room(uint32_t frame) {
    grid();
    exitPad(frame);
    lasers(frame);
    cones();
    if (S.decoyTimer) {
        int x = SX(S.decoyX, S.decoyY), y = SY(S.decoyX, S.decoyY);
        int r = zs(2 + (int)(S.decoyTimer % 15));
        gfx_ellipse(x, y, r, r / 2, C_YELLOW);
        sprite(SPR_DECOY, x, y, false, REMAP_ICON, false);
    }

    int pk = (S.p.x >> 8) + (S.p.y >> 8);
    for (int s = 0; s <= 2 * (N - 1); s++) {
        for (int x = 0; x < N; x++) {
            int y = s - x;
            if (y < 0 || y >= N) continue;
            if (!S.h[y][x] || offScreen(x, y)) continue;
            if (ghostly(x, y)) ghostBlock(x, y); else block(x, y);
        }
        for (int i = 0; i < S.ng; i++)
            if ((S.g[i].x >> 8) + (S.g[i].y >> 8) == s) drawGuard(S.g[i], false);
        if (S.cardX + S.cardY == s) keycard(frame, false);
        if (S.crystX + S.crystY == s) roomCrystal(frame, false);
        if (pk == s) drawPlayer(false);
    }

    // X-ray: everyone again, dotted. A crystal behind a wall shows as a glint.
    for (int i = 0; i < S.ng; i++) drawGuard(S.g[i], true);
    drawPlayer(true);
    keycard(frame, true);
    roomCrystal(frame, true);

    cameras(frame);

    // The pistol's laser sight, the last dart's tracer, the knife's swing.
    if (S.aiming) {
        int ex, ey, hit;
        aimRay(ex, ey, hit);
        int x0 = SX(S.p.x, S.p.y), y0 = SY(S.p.x, S.p.y, 9);
        int x1 = SX(ex, ey), y1 = SY(ex, ey, 9);
        gfx_line(x0, y0, x1, y1, C_ALERT);
        gfx_fillRect(x1 - 1, y1 - 1, 3, 3, (frame & 2) ? C_WHITE : C_ALERT);
        if (hit >= 0) {                         // a lock: brackets round the guard
            int gx = SX(S.g[hit].x, S.g[hit].y), gy = SY(S.g[hit].x, S.g[hit].y);
            if (big()) gfx_rect(gx - 8, gy - 25, 17, 27, C_ALERT);
            else       gfx_rect(gx - 6, gy - 16, 13, 18, C_ALERT);
        }
    }
    if (S.shotTimer)
        gfx_line(SX(S.p.x, S.p.y), SY(S.p.x, S.p.y, 9), SX(S.shotX, S.shotY), SY(S.shotX, S.shotY, 9), C_WHITE);
    bool pf, pflip;
    view(S.p.face, pf, pflip);
    if (S.swishTimer && !(big() && pf)) {       // (the 2x front sprite draws its own swing)
        int cs = fx::icos(S.p.face), sn = fx::isin(S.p.face);
        int x = SX(S.p.x, S.p.y) + (cs - sn) * zs(8) / 362, y = SY(S.p.x, S.p.y, 8) + (cs + sn) * zs(8) / 724;
        int t = zs(6 - S.swishTimer);
        gfx_line(x - zs(3) + t, y - zs(4) + t, x + zs(3) - t / 2, y + zs(2), C_WHITE);
    }

    // "!" and "?" over heads.
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        if (!g.mark) continue;
        int x = SX(g.x, g.y), y = SY(g.x, g.y) - (big() ? 30 : 22) - (g.type == GT_DRONE ? zs(4) : 0);
        text35(x - 1, y, g.st == CHASE ? "!" : "?", g.st == CHASE ? C_ALERT : C_YELLOW);
    }
    rain(frame);
    chaff(frame);
    edgeArrows(frame);
}

// ---------------------------------------------------------------------------
// The HUD

static void timeText(char *b, uint16_t frames) {
    uint16_t s = frames / EGC_FPS;
    uint8_t m = s / 60; s %= 60;
    char *q = b;
    if (m >= 10) *q++ = '0' + m / 10;
    *q++ = '0' + m % 10;
    *q++ = ':';
    *q++ = '0' + s / 10;
    *q++ = '0' + s % 10;
    *q = 0;
}

static uint32_t hudFrame;
static void hud() {
    gfx_fillRect(0, 0, 128, 8, C_BG);
    gfx_fillRect(0, 120, 128, 8, C_BG);
    text35(2, 2, ROOMS[S.room].name, C_EDGE);
    if (roomHasCrystal(S.room)) {           // hollow: still in the room; flashing: carried; filled: yours
        bool mine = S.crystX == 0xFF;
        if (S.hasCrystal)  crystalMark(27, 4, (hudFrame & 4) ? C_WHITE : C_PURPLE, C_PURPLE);
        else if (mine)     crystalMark(27, 4, C_PURPLE, C_PURPLE);
        else               crystalMark(27, 4, C_GRAY, 0);
    }
    if (S.level == ALERT) {
        char b[12] = "ALERT ";
        uint16_t t = (S.alertTimer + EGC_FPS - 1) / EGC_FPS;
        b[6] = '0' + t / 10; b[7] = '0' + t % 10; b[8] = 0;
        gfx_fillRect(126 - text35Width(b) - 2, 0, text35Width(b) + 4, 8, C_ALERT);
        text35(126 - text35Width(b), 2, b, C_BG);
    } else if (S.level == CAUTION) {
        text35(126 - text35Width("CAUTION"), 2, "CAUTION", C_YELLOW);
    } else {
        text35(126 - text35Width("HIDDEN"), 2, "HIDDEN", C_PLAYER);
    }
    text35(2, 121, "CARD", S.hasCard ? C_YELLOW : C_GRAY);
    char b[12];
    // The equipped item: icon, name, and what's left of it.
    sprite(ICONS[S.equip], 23 + 4, 127, false, REMAP_ICON, false);
    int x = 35 + text35(35, 121, S.carry >= 0 ? "DRAGGING" : itemName(S.equip), S.carry >= 0 ? C_YELLOW : C_WHITE);
    if (S.equip == IT_PISTOL || S.equip == IT_DECOY || S.equip == IT_CHAFF) {
        b[0] = '0' + S.ammo[S.equip] % 10; b[1] = 0;
        text35(x + 3, 121, b, S.ammo[S.equip] ? C_YELLOW : C_ALERT);
    }
    strcpy(b, "KO 0");
    b[3] = '0' + (S.kos % 10);
    text35(80, 121, b, C_GRAY);
    timeText(b, S.frames);
    text35(126 - text35Width(b), 121, b, C_EDGE);

    if (S.msgTimer) {
        int w = text35Width(S.msg);
        gfx_fillRect(62 - w / 2, 108, w + 5, 9, C_BG);
        gfx_rect(62 - w / 2, 108, w + 5, 9, C_YELLOW);
        text35(65 - w / 2, 110, S.msg, C_YELLOW);
    }
    if (S.level == ALERT) {
        gfx_rect(0, 0, 128, 128, C_ALERT);
        gfx_rect(1, 8, 126, 112, C_ALERT);
    }
}

// ---------------------------------------------------------------------------
// Screens

static void centre(int y, const char *s, uint8_t c) { text35(64 - text35Width(s) / 2, y, s, c); }

// ---------------------------------------------------------------------------
// The camera. In play it is zoomed to 2x and follows the player; an alert
// eases it out to the whole room at 1x and back in when the alert ends.

static const int ZOOM_FRAMES = 12;      // 0.4 s each way
static int zoomT;                       // 0 = zoomed in, ZOOM_FRAMES = out
static int camX, camY;                  // the point it follows (world), smoothed
static int roomTop;                     // the tallest wall, in px at 1x

void cameraReset() {
    zoomT = 0;
    camX = S.p.x; camY = S.p.y;
    int h = 0;
    for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) if (S.h[y][x] > h) h = S.h[y][x];
    roomTop = h * LEVEL;
}

void cameraTick() {
    if (S.level == ALERT) { if (zoomT < ZOOM_FRAMES) zoomT++; }
    else if (zoomT > 0) zoomT--;
    camX += (S.p.x - camX) / 4;
    camY += (S.p.y - camY) / 4;
}

static void cameraApply() {
    int t = zoomT * 256 / ZOOM_FRAMES;          // smoothstep it
    int k = t * t * (768 - 2 * t) >> 16;        // 0..256
    Z = 32 - (16 * k >> 8);
    // Follow: the followed point at (64, 74), kept within the room.
    int fx = 64 * 16 - (((camX - camY) * Z) >> 5);
    int fy = 74 * 16 - (((camX + camY) * Z) >> 6);
    int half = 64 * Z;                          // the floor's half-width, 1/16 px
    if (fx > half) fx = half;
    if (fx < 128 * 16 - half) fx = 128 * 16 - half;
    int lo = 120 * 16 - 64 * Z, hi = 10 * 16 + roomTop * Z;
    if (fy < lo) fy = lo;
    if (fy > hi) fy = hi;
    // Out: the old fixed view of the whole room.
    OX16 = fx + ((64 * 16 - fx) * k >> 8);
    OY16 = fy + ((46 * 16 - fy) * k >> 8);
}

void renderPlay(uint32_t frame) {
    drawFrame = hudFrame = frame;
    cameraApply();
    gfx_clear(C_BG);
    gfx_setClip(0, 8, 128, 112);        // the HUD's bars are drawn over the rest
    room(frame);
    gfx_resetClip();
    hud();
}

// The pause screen: the room from overhead, live, turned to match the play
// view (its back corner at the top). Walls, the exit (a ring), the keycard
// and crystal if they're still there, lasers, cameras, every enemy with a
// tick the way it faces, and you, blinking. A tile is a 10-pixel diamond.
static int mx, my;
// A facing (1/256 turns) in eighths to a pixel beside a 3x3 dot on the map.
static const int8_t DX[8] = { 2, 0, -2, -2, -2, 0, 2, 2 }, DY[8] = { 2, 2, 2, 0, -2, -2, -2, 0 };
static void toMap(int wx, int wy) { mx = 64 + ((wx - wy) * 5 >> 8); my = 21 + ((wx + wy) * 5 >> 8); }
static void mapDot(int wx, int wy, uint8_t c, int face = -1) {
    toMap(wx, wy);
    gfx_fillRect(mx - 1, my - 1, 3, 3, c);
    if (face >= 0) gfx_pixel(mx + DX[((face + 16) >> 5) & 7], my + DY[((face + 16) >> 5) & 7], C_YELLOW);
}
static void tileDot(int tx, int ty, uint8_t c) { mapDot(tx * TILE + 128, ty * TILE + 128, c); }

void renderPause(uint32_t frame) {
    gfx_fillRect(6, 9, 116, 110, C_BG);
    gfx_rect(6, 9, 116, 110, C_EDGE);
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            int cx = 64 + (x - y) * 5, cy = 26 + (x + y) * 5;
            if (!S.h[y][x]) { gfx_pixel(cx, cy, C_GRID); continue; }    // floor: a dot per tile
            for (int r = 0; r < 5; r++) gfx_fillRect(cx - r, cy - 4 + r, 2 * r + 1, 9 - 2 * r, C_EDGE);
        }
    tileDot(S.exitX, S.exitY, C_BG);
    gfx_rect(mx - 2, my - 2, 5, 5, C_EXIT);
    if (!S.hasCard) tileDot(S.cardX, S.cardY, C_YELLOW);
    if (S.crystX != 0xFF && !S.hasCrystal) tileDot(S.crystX, S.crystY, C_PURPLE);
    for (int i = 0; i < S.nl && !S.chaffTimer; i++)
        cline(64 + (S.lx0[i] - S.ly0[i]) * 5, 26 + (S.lx0[i] + S.ly0[i]) * 5,
              64 + (S.lx1[i] - S.ly1[i]) * 5, 26 + (S.lx1[i] + S.ly1[i]) * 5, C_ALERT);
    for (int i = 0; i < S.nc; i++) mapDot(S.camX[i], S.camY[i], C_PURPLE, S.camFace[i]);
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        mapDot(g.x, g.y, g.st == KO ? C_GRAY : g.st == CHASE ? C_ALERT : C_GUARD, g.st == KO ? -1 : g.face);
    }
    mapDot(S.p.x, S.p.y, (frame & 8) ? C_PLAYER : C_WHITE);
    centre(105, "START RESUME", C_GRAY);
    centre(111, "B CITY MAP", C_GRAY);
}

void renderItems() {
    int n = 0;
    for (int i = 0; i < IT_COUNT; i++) if (S.items & (1 << i)) n++;
    int h = 14 + n * 12;
    gfx_fillRect(4, 14, 66, h, C_BG);
    gfx_rect(4, 14, 66, h, C_EDGE);
    text35(9, 17, "ITEMS", C_EDGE);
    int y = 26;
    for (int i = 0; i < IT_COUNT; i++) {
        if (!(S.items & (1 << i))) continue;
        bool sel = i == S.menuSel;
        if (sel) gfx_rect(6, y - 2, 62, 11, C_YELLOW);
        sprite(ICONS[i], 9 + 4, y + 6, false, REMAP_ICON, false);
        int x = 21 + text35(21, y + 1, itemName(i), sel ? C_YELLOW : C_WHITE);
        if (i == IT_PISTOL || i == IT_DECOY || i == IT_CHAFF) {
            char b[2] = { (char)('0' + S.ammo[i] % 10), 0 };
            text35(x + 4, y + 1, b, S.ammo[i] ? C_YELLOW : C_ALERT);
        }
        y += 12;
    }
}

void renderCaught(uint32_t frame) {
    renderPlay(frame);
    gfx_fillRect(24, 46, 80, 34, C_BG);
    gfx_rect(24, 46, 80, 34, C_ALERT);
    text35x2(64 - text35x2Width("CAUGHT") / 2, 51, "CAUGHT", C_ALERT);
    centre(70, "A RETRY  B MAP", C_GRAY);
}

void renderClear(uint8_t best, int8_t log, bool crystalNew) {
    gfx_clear(C_BG);
    centre(6, "MISSION CLEAR", C_PLAYER);
    centre(15, ROOMS[S.room].name, C_EDGE);
    gfx_hline(10, 24, 108, C_GRID);
    char b[12];
    text35(12, 32, "TIME", C_GRAY);   timeText(b, S.frames); text35(52, 32, b, C_WHITE);
    text35(12, 42, "ALERTS", C_GRAY); b[0] = '0' + S.alerts % 10; b[1] = 0;
    text35(52, 42, b, S.alerts ? C_ALERT : C_PLAYER);
    text35(12, 52, "KO", C_GRAY);     b[0] = '0' + S.kos % 10;
    text35(52, 52, b, C_WHITE);
    text35(12, 62, "BEST", C_GRAY);   text35(52, 62, rankName(best), C_YELLOW);

    gfx_rect(86, 30, 30, 36, C_YELLOW);
    // The rank, big: 3x5 bits a letter, D to S, top row in the top bits. (The
    // library's scaled text would bring in a whole second font.)
    static const uint16_t RANK[6] = { 0, 0x6B6E, 0x3923, 0x6BAE, 0x2BED, 0x388E };
    for (int i = 0; i < 15; i++)
        if (RANK[S.rank] & (0x4000 >> i)) gfx_fillRect(92 + i % 3 * 6, 33 + i / 3 * 6, 6, 6, C_YELLOW);

    int x = 12;
    if (S.ghost)  { gfx_rect(x, 76, 30, 10, C_PLAYER); text35(x + 4, 79, "GHOST", C_PLAYER); x += 34; }
    if (S.silent) { gfx_rect(x, 76, 34, 10, C_EDGE);   text35(x + 4, 79, "SILENT", C_EDGE); x += 38; }
    if (S.rank > best) { gfx_rect(x, 76, 38, 10, C_YELLOW); text35(x + 4, 79, "NEW BEST", C_YELLOW); }

    if (crystalNew) {
        crystal(18, 95, 3, 5, hudFrame++, false, false);
        text35(26, 90, "DATA CRYSTAL SECURED", C_PURPLE);
    }
    if (log >= 0) centre(104, "A READ DATA LOG", C_PURPLE);
    else {
        const District &D = DISTRICTS[districtOf(S.room)];
        centre(104, S.room == BOSS_ROOM ? "A CONTINUE" : S.room + 1 < D.first + D.count ? "A NEXT ROOM" : "A CITY MAP", C_WHITE);
    }
    centre(114, "B RETRY  START MAP", C_GRAY);
}

// A data log: a message from the stranger on 915.0, typed out a letter at a
// time (A skips nothing; it's short). The last one is VR-00's ending.
void renderLog(uint8_t idx, uint32_t t) {
    gfx_clear(C_BG);
    gfx_rect(3, 3, 122, 122, C_PURPLE);
    bool end = idx >= LOG_COUNT;
    char b[24];
    if (end) strcpy(b, "915.0 // THE CORE");
    else {
        strcpy(b, "DATA LOG 0/7");
        b[9] = '1' + idx; b[11] = '0' + LOG_COUNT;
    }
    text35(9, 8, b, C_PURPLE);
    gfx_hline(9, 16, 110, C_GRID);
    crystal(24, 38, 7, 12, t, false, false);
    text35(44, 28, "915.0 MHZ", C_GRAY);
    text35(44, 37, end ? "SIGNAL CLEAR" : "INCOMING", (t & 16) || end ? C_EDGE : C_BG);
    // Typed out: two letters a frame.
    static char buf[160];
    const char *m = LOGS[idx];
    uint32_t n = t * 2, i = 0;
    for (; m[i] && i < n && i < sizeof buf - 1; i++) buf[i] = m[i];
    buf[i] = 0;
    text35(9, 62, buf, C_WHITE);
    if (!m[i]) centre(112, end ? "A CITY MAP" : "A CONTINUE", (t & 16) ? C_YELLOW : C_WHITE);
}

// A radio call: the caller's face in a little screen, their name and
// frequency, and the page typed out two letters a frame. who 0xFF: no one
// (the narrator). choice >= 0: a YES / NO question under it.
void renderComms(uint8_t who, const char *text, int len, uint32_t t, int8_t choice) {
    gfx_clear(C_BG);
    static const char *const NAME[3] = { "COL. HALE", "ECHO", "THE ARCHIVIST" };
    static const char *const FREQ[3] = { "141.80", "915.0", "---.--" };
    static const uint8_t COL[3] = { C_GRAY, C_PLAYER, C_PURPLE };
    if (who < 3) {
        uint8_t c = COL[who];
        gfx_rect(6, 6, 38, 38, c);
        int j = (who == ECHO && (t & 31) < 3) ? 2 : 0;                   // Echo's signal jitters
        // A wireframe head: an octagon, eyes, mouth, and each caller's mark.
        gfx_line(17 + j, 13, 33 + j, 13, c); gfx_line(33 + j, 13, 37 + j, 19, c);
        gfx_line(37 + j, 19, 37 + j, 31, c); gfx_line(37 + j, 31, 30 + j, 38, c);
        gfx_line(30 + j, 38, 20 + j, 38, c); gfx_line(20 + j, 38, 13 + j, 31, c);
        gfx_line(13 + j, 31, 13 + j, 19, c); gfx_line(13 + j, 19, 17 + j, 13, c);
        if (who == HALE) {                                               // brows and a moustache
            gfx_hline(17, 21, 6, C_WHITE); gfx_hline(27, 21, 6, C_WHITE);
            gfx_hline(19, 24, 3, c); gfx_hline(28, 24, 3, c);
            gfx_line(19, 31, 25, 29, C_WHITE); gfx_line(25, 29, 31, 31, C_WHITE);
        } else if (who == ECHO) {                                        // your bandana
            gfx_hline(13 + j, 20, 25, C_EDGE); gfx_line(37 + j, 20, 41 + j, 25, C_EDGE);
            gfx_hline(19 + j, 25, 3, C_WHITE); gfx_hline(28 + j, 25, 3, C_WHITE);
            gfx_hline(21 + j, 32, 8, c);
        } else {                                                         // one great eye
            gfx_ellipse(25, 25, 8, 4, c);
            gfx_fillRect(24 + (int)((t >> 4) % 3) - 1, 24, 3, 3, C_ALERT);
            gfx_hline(20, 33, 10, c);
        }
        for (int y = 8; y < 43; y += 2) if (((y + t) & 6) == 0) gfx_hline(7, y, 36, C_BG);   // scanlines
        text35(50, 10, NAME[who], c);
        text35(50, 19, FREQ[who], C_GRAY);
        if ((t & 16) && (int)t * 2 < len) text35(50, 30, "INCOMING", C_EDGE);
    }
    static char buf[200];
    int n = (int)(t * 2);
    if (n > len) n = len;
    if (n > (int)sizeof buf - 1) n = sizeof buf - 1;
    memcpy(buf, text, n); buf[n] = 0;
    text35(8, who < 3 ? 54 : 40, buf, C_WHITE);
    if (n < len) return;
    if (choice >= 0) {
        text35(28, 98, choice ? "> YES" : "  YES", choice ? C_ALERT : C_GRAY);
        text35(74, 98, choice ? "  NO" : "> NO", choice ? C_GRAY : C_YELLOW);
    }
    if (t & 16) centre(114, text[len] == '|' ? "A MORE" : "A", C_YELLOW);
}

// The city map: the rooms as blocks on an isometric grid, four to a row.
// Cleared rooms are green, the next one cyan, locked ones grey; the last
// room is a red tower.
void renderSelect(uint8_t sel, const uint8_t *best, uint32_t frame, uint8_t district, bool harbour) {
    gfx_clear(C_BG);
    const District &D = DISTRICTS[district];
    text35(2, 2, D.name, C_EDGE);
    int cleared = 0, held = 0, total = 0;
    for (int i = D.first; i < D.first + D.count; i++) {
        if (best[i] & 7) cleared++;
        if (roomHasCrystal(i)) { total++; if (best[i] & 0x80) held++; }
    }
    bool secret = district == 0 && held >= total;   // VR-00 rises on the map
    char b[8];
    b[0] = '0' + cleared / 10; b[1] = '0' + cleared % 10; b[2] = '/';
    b[3] = '0' + D.count / 10; b[4] = '0' + D.count % 10; b[5] = 0;
    text35(126 - text35Width(b), 2, b, C_PLAYER);
    crystalMark(70, 4, C_PURPLE, held ? C_PURPLE : 0);
    b[0] = '0' + held; b[1] = '/'; b[2] = '0' + total; b[3] = 0;
    text35(75, 2, b, C_PURPLE);

    // Back to front: by row + column. VR-00 sits under the first column.
    const int cols = 4, rows = (D.count + cols - 1) / cols + (secret ? 1 : 0);
    for (int s = 0; s <= cols - 1 + rows - 1; s++)
        for (int a = 0; a < cols; a++) {
            int r = s - a, li = r * cols + a, i = D.first + li;
            if (r < 0 || r >= rows) continue;
            if (li > D.count || (li == D.count && !secret)) continue;
            int cx = 64 + (a - r) * 16 - 8, cy = 26 + (a + r) * 8;
            if (li == D.count) {             // the core: a crystal over a dark slab
                cx = 20; cy = 70;                // in the open, below the first column
                int h = 2;
                uint8_t e = (best[i] & 7) ? C_PLAYER : C_PURPLE;
                gfx_line(cx, cy - 6 - h, cx + 12, cy - h, e); gfx_line(cx + 12, cy - h, cx, cy + 6 - h, e);
                gfx_line(cx, cy + 6 - h, cx - 12, cy - h, e); gfx_line(cx - 12, cy - h, cx, cy - 6 - h, e);
                crystal(cx, cy - 14 + ((frame >> 4) & 1), 5, 9, frame, false, false);
                if (i == sel) {
                    int my = cy - 30 + ((frame >> 3) & 1);
                    gfx_line(cx - 2, my, cx + 2, my, C_YELLOW);
                    gfx_line(cx - 1, my + 1, cx + 1, my + 1, C_YELLOW);
                    gfx_pixel(cx, my + 2, C_YELLOW);
                }
                continue;
            }
            bool open = li == 0 ? (district == 0 || harbour) : (best[i - 1] & 7);
            bool last = li == D.count - 1;
            bool done = best[i] & 7;
            int h = last ? 14 : done ? 6 : open ? 3 : 1;
            uint8_t top = last ? C_GUARD_DK : done ? C_PLAYER_DK : open ? C_TOP : C_BG;
            uint8_t edge = last ? C_ALERT : done ? C_PLAYER : open ? C_EDGE : C_GRAY;
            int16_t t[8] = { (int16_t)(cx * 16), (int16_t)((cy - 6 - h) * 16), (int16_t)((cx + 12) * 16), (int16_t)((cy - h) * 16),
                             (int16_t)(cx * 16), (int16_t)((cy + 6 - h) * 16), (int16_t)((cx - 12) * 16), (int16_t)((cy - h) * 16) };
            int16_t l[8] = { (int16_t)((cx - 12) * 16), (int16_t)((cy - h) * 16), (int16_t)(cx * 16), (int16_t)((cy + 6 - h) * 16),
                             (int16_t)(cx * 16), (int16_t)((cy + 6) * 16), (int16_t)((cx - 12) * 16), (int16_t)(cy * 16) };
            int16_t rr[8] = { (int16_t)(cx * 16), (int16_t)((cy + 6 - h) * 16), (int16_t)((cx + 12) * 16), (int16_t)((cy - h) * 16),
                              (int16_t)((cx + 12) * 16), (int16_t)(cy * 16), (int16_t)(cx * 16), (int16_t)((cy + 6) * 16) };
            fillConvex(l, 4, C_LEFT);
            fillConvex(rr, 4, C_RIGHT);
            fillConvex(t, 4, top);
            gfx_line(cx, cy - 6 - h, cx + 12, cy - h, edge);
            gfx_line(cx + 12, cy - h, cx, cy + 6 - h, edge);
            gfx_line(cx, cy + 6 - h, cx - 12, cy - h, edge);
            gfx_line(cx - 12, cy - h, cx, cy - 6 - h, edge);
            gfx_line(cx - 12, cy - h, cx - 12, cy, edge);
            gfx_line(cx + 12, cy - h, cx + 12, cy, edge);
            gfx_line(cx, cy + 6 - h, cx, cy + 6, edge);
            gfx_line(cx - 12, cy, cx, cy + 6, edge);
            gfx_line(cx, cy + 6, cx + 12, cy, edge);
            if (roomHasCrystal(i) && open) {   // its crystal: filled once yours
                bool mine = best[i] & 0x80;
                crystalMark(cx, cy - h, mine ? C_WHITE : C_PURPLE, mine ? C_PURPLE : 0);
            }
            if (i == sel && (frame & 8)) {
                gfx_line(cx, cy - 7 - h, cx + 13, cy - h, C_YELLOW);
                gfx_line(cx + 13, cy - h, cx, cy + 7 - h, C_YELLOW);
                gfx_line(cx, cy + 7 - h, cx - 13, cy - h, C_YELLOW);
                gfx_line(cx - 13, cy - h, cx, cy - 7 - h, C_YELLOW);
            }
            if (i == sel) {                                  // a marker bobbing over it
                int my = cy - h - 14 + ((frame >> 3) & 1);
                gfx_line(cx - 2, my, cx + 2, my, C_YELLOW);
                gfx_line(cx - 1, my + 1, cx + 1, my + 1, C_YELLOW);
                gfx_pixel(cx, my + 2, C_YELLOW);
            }
        }

    // About the room under the cursor.
    gfx_hline(4, 84, 120, C_GRID);
    const RoomDef &r = ROOMS[sel];
    bool open = sel == SECRET_ROOM || sel == D.first || (best[sel - 1] & 7);
    text35x2(6, 89, r.name, open ? (sel == SECRET_ROOM ? C_PURPLE : C_YELLOW) : C_GRAY);
    if (!open) text35(6, 103, "LOCKED", C_GRAY);
    else {
        text35(6, 103, "BEST", C_GRAY);
        text35(26, 103, rankName(best[sel] & 7), (best[sel] & 7) ? C_YELLOW : C_GRAY);
    }
    if (sel == SECRET_ROOM) {
        text35(76, 90, "THE CORE", C_PURPLE);
        text35(76, 99, "915.0", C_GRAY);
    } else if (roomHasCrystal(sel) && open && !(r.item && !(best[sel] & 7))) {
        bool mine = best[sel] & 0x80;
        crystalMark(80, 93, mine ? C_WHITE : C_PURPLE, mine ? C_PURPLE : 0);
        text35(86, 90, "CRYSTAL", C_PURPLE);
        text35(76, 99, mine ? "SECURED" : "NOT FOUND", mine ? C_PLAYER : C_GRAY);
    } else if (r.item) {                                         // the item it hands out
        sprite(ICONS[r.item], 82 + 4, 95, false, REMAP_ICON, false);
        text35(94, 90, "NEW", C_PLAYER);
        text35(76, 99, itemName(r.item), C_WHITE);
    } else if (district == 1 && open) {                         // what's waiting in there
        static const char *const KIND[6] = { "", "DRONES", "DOGS", "HEAVIES", "SNIPER", "ARCHIVIST" };
        int y = 90;
        uint8_t seen = 0;
        for (int k = 0; k < r.nGuards && y < 108; k++) {
            uint8_t t = r.guards[k].n >> 4;
            if (!t || (seen & (1 << t))) continue;
            seen |= 1 << t;
            text35(76, y, KIND[t], C_GUARD);
            y += 9;
        }
    } else if (r.nCams) {
        gfx_fillRect(80, 90, 5, 4, C_PURPLE);
        text35(88, 90, "CAMERAS", C_PURPLE);
    }
    if (harbour) text35(64 - text35Width("SEL MAP") / 2, 120, "SEL MAP", C_GRAY);
    text35(6, 120, "A START", C_WHITE);
    text35(126 - text35Width("B TITLE"), 120, "B TITLE", C_GRAY);
}

// The title's cast: kind, where (half tiles), then a beat back and forth
// along x (len > 0) or y (len < 0) of |len| half tiles, or, with no beat,
// a sentry looking around `face`.
static const int8_t CAST[][4] = {
    { GT_GUARD,  11, 13,  4 },              // a guard along the front row
    { GT_DOG,    15,  3, -6 },              // a dog up and down the right edge
    { GT_DRONE,   9,  7,  5 },              // a drone over the middle
    { GT_HEAVY,   1, 13,  0 },              // a heavy at the front-left corner, looking up the city
    { GT_SNIPER, 13,  1,  0 },              // a sniper at the back, aiming down it
};

void renderTitle(uint32_t frame) {
    Z = 16; OX16 = 64 * 16; OY16 = 62 * 16;
    gfx_clear(C_BG);
    grid();

    S.ng = sizeof CAST / sizeof CAST[0]; S.nc = 0; S.chaffTimer = 0;
    for (int i = 0; i < S.ng; i++) {
        const int8_t *c = CAST[i];
        Guard &g = S.g[i];
        memset(&g, 0, sizeof g);
        g.type = (uint8_t)c[0];
        g.x = c[1] * 128; g.y = c[2] * 128;
        int len = abs(c[3]) * 128, p = (int)((frame * 3) % (2 * len + 1)), back = p > len;
        if (back) p = 2 * len - p;
        if (c[3] > 0) { g.x += p; g.face = back ? 128 : 0; }
        else if (c[3]) { g.y += p; g.face = back ? 192 : 64; }
        else { g.st = LOOK; g.timer = (uint16_t)frame; g.face = (uint8_t)(((i & 1) ? 192 : 64) + fx::isin((int)frame * 2) * 40 / 256); }
    }
    cones();

    for (int s = 0; s <= 2 * (N - 1); s++) {
        for (int x = 0; x < N; x++) {
            int y = s - x;
            if (y >= 0 && y < N && S.h[y][x]) block(x, y);
        }
        for (int i = 0; i < S.ng; i++)
            if ((S.g[i].x >> 8) + (S.g[i].y >> 8) == s) drawGuard(S.g[i], false);
    }

    // The fence along the front-left edge, with a gap, and you slipping out.
    for (int x = 0; x < 2048; x += 64) {
        if (x >= 640 && x < 896) continue;
        gfx_pixel(SX(x, 2048), SY(x, 2048), C_ALERT);
    }
    sprite(SPR_P_CROUCH, SX(760, 2200), SY(760, 2200), true, REMAP_P, false);

    // The title, with a glitch every few seconds.
    bool glitch = (frame % 96) < 3;
    int gx = glitch ? 2 : 0;
    centre(5, "ESCAPE FROM", C_EDGE);
    int w = text35x2Width("GRID CITY");
    text35x2(64 - w / 2 + 1 - gx, 14, "GRID CITY", C_GUARD);
    text35x2(64 - w / 2 + gx, 13, "GRID CITY", C_WHITE);
    if (glitch) { gfx_hline(0, 17, 128, C_BG); gfx_hline(30, 20, 60, C_BG); }
    gfx_hline(34, 27, 60, C_EDGE);
    if ((frame >> 4) & 1) { gfx_fillRect(48, 119, 32, 7, C_BG); centre(120, "PRESS A", C_YELLOW); }
}
