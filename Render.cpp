// Drawing. The room is a fixed isometric view: a tile is a 16x8 diamond, the
// 8x8 floor spans the screen's width, a height level is 8 px. Walls are drawn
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

static const int LEVEL = 8;         // px per height level
static int OY16 = 36 * 16;          // the floor's back corner, in 1/16 px

// World (1/256 tile) to screen, in 1/16 px and in px. z is in px.
static inline int sx16(int x, int y)        { return 1024 + ((x - y) >> 1); }
static inline int sy16(int x, int y, int z) { return OY16 + ((x + y) >> 2) - z * 16; }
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
static const uint8_t REMAP_BOX[5] = { 0, C_PLAYER, C_PLAYER_DK, C_LEFT, C_PLAYER };
static const uint8_t REMAP_ICON[5] = { 0, C_WHITE, C_GRAY, C_EDGE, C_ALERT };
static const uint8_t *const ICONS[IT_COUNT] = { SPR_I_HANDS, SPR_I_KNIFE, SPR_I_PISTOL, SPR_I_BOX, SPR_I_DECOY };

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

// ---------------------------------------------------------------------------
// Pieces of the room

static uint8_t hAt(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= N || ty >= N) return 0;
    return S.h[ty][tx];
}

static void grid() {
    for (int i = 0; i <= N; i++) {
        int a = i * TILE;
        gfx_line(SX(a, 0), SY(a, 0), SX(a, 2048), SY(a, 2048), C_GRID);
        gfx_line(SX(0, a), SY(0, a), SX(2048, a), SY(2048, a), C_GRID);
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
    gfx_line(SX(x0, y0), SY(x0, y0, z0), SX(x1, y1), SY(x1, y1, z1), C_EDGE);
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
    int16_t p[8] = { (int16_t)sx16(X + 128, Y + 32),  (int16_t)sy16(X + 128, Y + 32, 0),
                     (int16_t)sx16(X + 224, Y + 128), (int16_t)sy16(X + 224, Y + 128, 0),
                     (int16_t)sx16(X + 128, Y + 224), (int16_t)sy16(X + 128, Y + 224, 0),
                     (int16_t)sx16(X + 32, Y + 128),  (int16_t)sy16(X + 32, Y + 128, 0) };
    uint8_t c = S.hasCard ? C_EXIT : C_GRAY;
    fillConvex(p, 4, c, (frame >> 3) & 1);
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) & 3;
        gfx_line(p[i * 2] >> 4, p[i * 2 + 1] >> 4, p[j * 2] >> 4, p[j * 2 + 1] >> 4, c);
    }
}

static void keycard(uint32_t frame) {
    if (S.hasCard) return;
    int X = S.cardX * TILE + 128, Y = S.cardY * TILE + 128;
    int z = 4 + (fx::isin((int)frame * 8) * 2 / 256);
    int x = SX(X, Y), y = SY(X, Y, z);
    gfx_hline(x - 1, SY(X, Y) + 1, 3, C_GRID);       // its shadow
    int16_t p[8] = { (int16_t)(x * 16), (int16_t)((y - 3) * 16), (int16_t)((x + 3) * 16), (int16_t)(y * 16),
                     (int16_t)(x * 16), (int16_t)((y + 3) * 16), (int16_t)((x - 3) * 16), (int16_t)(y * 16) };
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
        if ((frame & 7) != 0) {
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
        gfx_line(t[2] >> 4, t[3] >> 4, t[4] >> 4, t[5] >> 4, col);
    }
}

static void cones() {
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        if (g.st == KO) continue;
        Cone c;
        cone(g.x, g.y, g.face, FOV, VIEW, c);
        fan(g.x, g.y, c, g.st == CHASE ? C_ALERT : C_YELLOW);
    }
    for (int i = 0; i < S.nc; i++) {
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
        int lx = x + (cs - sn) * 3 / 362, ly = y + (cs + sn) * 3 / 724;
        gfx_line(x, y - 3, x, y + 3, C_GRAY);                 // the bracket
        gfx_fillRect(x - 2, y - 2, 5, 4, C_PURPLE);
        gfx_rect(x - 2, y - 2, 5, 4, C_WHITE);
        gfx_pixel(lx, ly, S.camSees[i] && (frame & 4) ? C_ALERT : C_WHITE);
    }
}

static void drawPlayer(bool xray) {
    const Player &p = S.p;
    int x = SX(p.x, p.y), y = SY(p.x, p.y);
    bool front, flip;
    view(p.face, front, flip);
    if (!xray) gfx_hline(x - 3, y + 1, 7, C_GRID);              // contact shadow
    if (S.inBox) { sprite(SPR_BOX, x, y + 1, false, REMAP_BOX, xray); return; }
    const uint8_t *spr = p.crouch ? (front ? SPR_P_CROUCH : SPR_P_CROUCH_B)
                                  : P_WALK[front][p.moving ? (p.step >> 2) & 3 : 0];
    sprite(spr, x, y, flip, REMAP_P, xray);
}

static void drawGuard(const Guard &g, bool xray) {
    int x = SX(g.x, g.y), y = SY(g.x, g.y);
    if (g.st == KO) { sprite(SPR_G_KO, x, y, false, REMAP_G, xray); return; }
    bool front, flip;
    view(g.face, front, flip);
    if (!xray) gfx_hline(x - 3, y + 1, 7, C_GRID);
    bool walking = g.st == PATROL || g.st == INVESTIGATE || (g.st == CHASE && !g.timer);
    sprite(G_WALK[front][walking ? ((g.x + g.y) >> 5) & 3 : 0], x, y, flip, REMAP_G, xray);
}

static void room(uint32_t frame) {
    grid();
    exitPad(frame);
    keycard(frame);
    lasers(frame);
    cones();
    if (S.decoyTimer) {
        int x = SX(S.decoyX, S.decoyY), y = SY(S.decoyX, S.decoyY);
        int r = 2 + (int)(S.decoyTimer % 15);
        gfx_ellipse(x, y, r, r / 2, C_YELLOW);
        sprite(SPR_DECOY, x, y, false, REMAP_ICON, false);
    }

    int pk = (S.p.x >> 8) + (S.p.y >> 8);
    for (int s = 0; s <= 2 * (N - 1); s++) {
        for (int x = 0; x < N; x++) {
            int y = s - x;
            if (y < 0 || y >= N) continue;
            if (S.h[y][x]) block(x, y);
        }
        for (int i = 0; i < S.ng; i++)
            if ((S.g[i].x >> 8) + (S.g[i].y >> 8) == s) drawGuard(S.g[i], false);
        if (pk == s) drawPlayer(false);
    }

    // X-ray: everyone again, dotted.
    for (int i = 0; i < S.ng; i++) drawGuard(S.g[i], true);
    drawPlayer(true);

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
            gfx_rect(gx - 6, gy - 16, 13, 18, C_ALERT);
        }
    }
    if (S.shotTimer)
        gfx_line(SX(S.p.x, S.p.y), SY(S.p.x, S.p.y, 9), SX(S.shotX, S.shotY), SY(S.shotX, S.shotY, 9), C_WHITE);
    if (S.swishTimer) {
        int cs = fx::icos(S.p.face), sn = fx::isin(S.p.face);
        int x = SX(S.p.x, S.p.y) + (cs - sn) * 8 / 362, y = SY(S.p.x, S.p.y, 8) + (cs + sn) * 8 / 724;
        int t = 6 - S.swishTimer;
        gfx_line(x - 3 + t, y - 4 + t, x + 3 - t / 2, y + 2, C_WHITE);
    }

    // "!" and "?" over heads.
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        if (!g.mark) continue;
        int x = SX(g.x, g.y), y = SY(g.x, g.y) - 22;
        text35(x - 1, y, g.st == CHASE ? "!" : "?", g.st == CHASE ? C_ALERT : C_YELLOW);
    }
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

static void hud() {
    gfx_fillRect(0, 0, 128, 8, C_BG);
    gfx_fillRect(0, 120, 128, 8, C_BG);
    text35(2, 2, ROOMS[S.room].name, C_EDGE);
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
    if (S.equip == IT_PISTOL || S.equip == IT_DECOY) {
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

void renderPlay(uint32_t frame) {
    OY16 = 46 * 16;
    gfx_clear(C_BG);
    room(frame);
    hud();
}

void renderPause() {
    gfx_fillRect(34, 50, 60, 28, C_BG);
    gfx_rect(34, 50, 60, 28, C_EDGE);
    centre(55, "PAUSED", C_EDGE);
    centre(64, "START RESUME", C_GRAY);
    centre(70, "B CITY MAP", C_GRAY);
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
        if (i == IT_PISTOL || i == IT_DECOY) {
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

void renderClear(uint8_t best) {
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
    gfx_textScaled(92, 34, rankName(S.rank), C_YELLOW, 4);

    int x = 12;
    if (S.ghost)  { gfx_rect(x, 76, 30, 10, C_PLAYER); text35(x + 4, 79, "GHOST", C_PLAYER); x += 34; }
    if (S.silent) { gfx_rect(x, 76, 34, 10, C_EDGE);   text35(x + 4, 79, "SILENT", C_EDGE); x += 38; }
    if (S.rank > best) { gfx_rect(x, 76, 38, 10, C_YELLOW); text35(x + 4, 79, "NEW BEST", C_YELLOW); }

    centre(104, S.room + 1 < ROOM_COUNT ? "A NEXT ROOM" : "A CITY MAP", C_WHITE);
    centre(114, "B RETRY  START MAP", C_GRAY);
}

// The city map: the rooms as blocks on an isometric grid, four to a row.
// Cleared rooms are green, the next one cyan, locked ones grey; the last
// room is a red tower.
void renderSelect(uint8_t sel, const uint8_t *best, uint32_t frame) {
    gfx_clear(C_BG);
    text35(2, 2, "GRID CITY", C_EDGE);
    int cleared = 0;
    for (int i = 0; i < ROOM_COUNT; i++) if (best[i]) cleared++;
    char b[8];
    b[0] = '0' + cleared / 10; b[1] = '0' + cleared % 10; b[2] = '/';
    b[3] = '0' + ROOM_COUNT / 10; b[4] = '0' + ROOM_COUNT % 10; b[5] = 0;
    text35(126 - text35Width(b), 2, b, C_PLAYER);

    // Back to front: by row + column.
    const int cols = 4, rows = (ROOM_COUNT + cols - 1) / cols;
    for (int s = 0; s <= cols - 1 + rows - 1; s++)
        for (int a = 0; a < cols; a++) {
            int r = s - a, i = r * cols + a;
            if (r < 0 || r >= rows || i >= ROOM_COUNT) continue;
            int cx = 64 + (a - r) * 16 - 8, cy = 26 + (a + r) * 8;
            bool open = i == 0 || best[i - 1];
            bool last = i == ROOM_COUNT - 1;
            int h = last ? 14 : best[i] ? 6 : open ? 3 : 1;
            uint8_t top = last ? C_GUARD_DK : best[i] ? C_PLAYER_DK : open ? C_TOP : C_BG;
            uint8_t edge = last ? C_ALERT : best[i] ? C_PLAYER : open ? C_EDGE : C_GRAY;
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
    bool open = sel == 0 || best[sel - 1];
    text35x2(6, 89, r.name, open ? C_YELLOW : C_GRAY);
    if (!open) text35(6, 103, "LOCKED", C_GRAY);
    else {
        text35(6, 103, "BEST", C_GRAY);
        text35(26, 103, rankName(best[sel]), best[sel] ? C_YELLOW : C_GRAY);
    }
    if (r.item) {                                         // the item it hands out
        sprite(ICONS[r.item], 82 + 4, 95, false, REMAP_ICON, false);
        text35(94, 90, "NEW", C_PLAYER);
        text35(76, 99, itemName(r.item), C_WHITE);
    } else if (r.nCams) {
        gfx_fillRect(80, 90, 5, 4, C_PURPLE);
        text35(88, 90, "CAMERAS", C_PURPLE);
    }
    text35(6, 120, "A START", C_WHITE);
    text35(126 - text35Width("B TITLE"), 120, "B TITLE", C_GRAY);
}

void renderTitle(uint32_t frame) {
    OY16 = 62 * 16;
    gfx_clear(C_BG);
    grid();

    // The searchlight, from the tallest tower's roof, sweeping the floor.
    int t = (int)frame * 2;
    int lx = 3 * TILE + 128, ly = 2 * TILE + 128;
    int cx = 1024 + fx::icos(t) * 3, cy = 1100 + fx::isin(t) * 3;
    int16_t beam[6] = { (int16_t)sx16(lx, ly), (int16_t)sy16(lx, ly, 6 * LEVEL),
                        (int16_t)sx16(cx - 200, cy + 200), (int16_t)sy16(cx - 200, cy + 200, 0),
                        (int16_t)sx16(cx + 200, cy - 200), (int16_t)sy16(cx + 200, cy - 200, 0) };
    fillConvex(beam, 3, C_YELLOW, 0);

    for (int s = 0; s <= 2 * (N - 1); s++)
        for (int x = 0; x < N; x++) {
            int y = s - x;
            if (y >= 0 && y < N && S.h[y][x]) block(x, y);
        }
    gfx_pixel(SX(lx, ly), SY(lx, ly, 6 * LEVEL) - 1, (frame & 16) ? C_ALERT : C_GUARD_DK);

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
    if ((frame >> 4) & 1) centre(120, "PRESS A", C_YELLOW);
}
