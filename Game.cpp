// The rules. Integer maths only: world units are 1/256 tile.
#include "Game.h"
#include "Rooms.h"
#include <string.h>
#include <stdlib.h>

#include <chgame/Fx.h>

namespace game {

State S;

static const int PR = 60;           // player radius
static const int GR = 60;           // guard radius
static const int WALK = 20, SNEAK = 9;
static const int PATROL_SPD = 9, CHASE_SPD = 17;
static const int CATCH = 110;       // a chasing guard this close has you
static const int CHAFF_FRAMES = 150;   // 5 s of jammed cameras and lasers
static const int GRAB  = 200;
static const int KNIFE_REACH = 240;       // takedown reach

// ---------------------------------------------------------------------------
// Maths

uint8_t iatan2(int dy, int dx) {
    if (!dx && !dy) return 0;
    int ax = abs(dx), ay = abs(dy);
    int a;
    if (ax >= ay) {
        int t = (int)((int32_t)ay * 256 / ax);              // 0..256
        a = (32 * t + ((11 * t * (256 - t)) >> 8)) >> 8;   // atan, 0..32
    } else {
        int t = (int)((int32_t)ax * 256 / ay);
        a = 64 - ((32 * t + ((11 * t * (256 - t)) >> 8)) >> 8);
    }
    if (dx < 0) a = 128 - a;
    if (dy < 0) a = 256 - a;
    return (uint8_t)a;
}

static int32_t dist2(int dx, int dy) { return (int32_t)dx * dx + (int32_t)dy * dy; }

static int isqrt(int32_t v) {
    int32_t r = 0, b = 1L << 30;
    while (b > v) b >>= 2;
    while (b) {
        if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1;
        b >>= 2;
    }
    return (int)r;
}

static int angleDiff(uint8_t a, uint8_t b) { return abs((int8_t)(uint8_t)(a - b)); }

// ---------------------------------------------------------------------------
// The map

bool solidTile(int tx, int ty) {
    if (tx < 0 || ty < 0 || tx >= N || ty >= N) return true;
    return S.h[ty][tx] != 0;
}

static bool solidAt(int x, int y) { return solidTile(x >> 8, y >> 8); }

static bool blocked(int x, int y, int r) {
    return solidAt(x - r, y - r) || solidAt(x + r, y - r) ||
           solidAt(x - r, y + r) || solidAt(x + r, y + r);
}

// Move, sliding along walls one axis at a time.
static void slide(int16_t &x, int16_t &y, int vx, int vy, int r) {
    if (vx && !blocked(x + vx, y, r)) x += vx;
    if (vy && !blocked(x, y + vy, r)) y += vy;
}

// Nothing solid between two points (steps of 1/8 tile).
static bool clear(int x0, int y0, int x1, int y1) {
    int dx = x1 - x0, dy = y1 - y0;
    int n = (abs(dx) > abs(dy) ? abs(dx) : abs(dy)) / 32;
    for (int i = 1; i < n; i++)
        if (solidAt(x0 + dx * i / n, y0 + dy * i / n)) return false;
    return true;
}

// walls: false for a drone, which sees over them.
void cone(int x, int y, uint8_t face, int fov, int range, Cone &c, bool walls) {
    for (int i = 0; i < RAYS; i++) {
        uint8_t a = (uint8_t)(face - fov + (2 * fov * i) / (RAYS - 1));
        int cx = fx::icos(a), sy = fx::isin(a);     // -256..256
        int d = 32;
        for (; d < range; d += 32)
            if (walls && solidAt(x + cx * d / 256, y + sy * d / 256)) break;
        c.x[i] = x + cx * d / 256;
        c.y[i] = y + sy * d / 256;
    }
}

// The next point to walk to on the way to (tx, ty): a breadth-first search
// over the 64 tiles from the goal, then one step downhill.
static void route(int x, int y, int tx, int ty, int &nx, int &ny) {
    int gx = tx >> 8, gy = ty >> 8, sx = x >> 8, sy = y >> 8;
    nx = tx; ny = ty;
    if (gx == sx && gy == sy) return;
    if (solidTile(gx, gy)) return;
    uint8_t dist[N * N];
    uint8_t q[N * N];
    memset(dist, 0xFF, sizeof dist);
    uint8_t head = 0, tail = 0;
    dist[gy * N + gx] = 0; q[tail++] = (uint8_t)(gy * N + gx);
    static const int8_t DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 };
    while (head < tail) {
        uint8_t c = q[head++];
        int cx = c % N, cy = c / N;
        for (int k = 0; k < 4; k++) {
            int ex = cx + DX[k], ey = cy + DY[k];
            if (solidTile(ex, ey)) continue;
            uint8_t e = (uint8_t)(ey * N + ex);
            if (dist[e] != 0xFF) continue;
            dist[e] = dist[c] + 1;
            q[tail++] = e;
        }
    }
    uint8_t best = dist[sy * N + sx];
    int bx = sx, by = sy;
    for (int k = 0; k < 4; k++) {
        int ex = sx + DX[k], ey = sy + DY[k];
        if (solidTile(ex, ey)) continue;
        if (dist[ey * N + ex] < best) { best = dist[ey * N + ex]; bx = ex; by = ey; }
    }
    nx = bx * TILE + 128; ny = by * TILE + 128;
}

// Walk toward (tx, ty) at a speed; true when there.
static bool walkTo(Guard &g, int tx, int ty, int spd) {
    if (g.type == GT_DOG) spd = spd * 3 / 2;           // dogs run
    else if (g.type == GT_HEAVY) spd = spd * 3 / 4;    // armour is heavy
    int nx = tx, ny = ty;
    if (g.type == GT_DRONE) {                          // flies straight, over everything
        int dx = tx - g.x, dy = ty - g.y, d = isqrt(dist2(dx, dy));
        if (d <= spd) { g.x = tx; g.y = ty; return true; }
        g.face = iatan2(dy, dx);
        g.x += dx * spd / d; g.y += dy * spd / d;
        return false;
    }
    route(g.x, g.y, tx, ty, nx, ny);
    int dx = nx - g.x, dy = ny - g.y;
    int d = isqrt(dist2(dx, dy));
    if (abs(tx - g.x) < spd && abs(ty - g.y) < spd) { g.x = tx; g.y = ty; return true; }
    if (d == 0) return true;
    g.face = iatan2(dy, dx);
    slide(g.x, g.y, dx * spd / d, dy * spd / d, GR);
    return false;
}

// ---------------------------------------------------------------------------
// Loading

void loadMap(const ::Map &map) {
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            uint8_t t = tileAt(map, y * N + x);
            S.h[y][x] = t <= 7 ? t : 0;
        }
}

static void setWaypoint(Guard &g) {
    const GuardDef &d = ROOMS[S.room].guards[g.def];
    g.tx = d.wx[g.wp] * TILE + 128;
    g.ty = d.wy[g.wp] * TILE + 128;
}

void loadRoom(uint8_t idx) {
    Screen keep = S.screen;
    memset(&S, 0, sizeof S);
    S.screen = keep;
    S.room = idx;
    S.crystX = 0xFF;
    S.cardX = 0xFF;
    const RoomDef &r = ROOMS[idx];
    loadMap(FLOORS[r.floor]);
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
            uint8_t t = tileAt(FLOORS[r.floor], y * N + x);
            if (t == T_START) { S.p.x = x * TILE + 128; S.p.y = y * TILE + 128; S.p.face = 32; }
            if (t == T_CARD) { S.cardX = x; S.cardY = y; }
            if (t == T_CRYSTAL) { S.crystX = x; S.crystY = y; }
            if (t == T_EXIT) { S.exitX = x; S.exitY = y; }
        }
    S.ng = r.nGuards;
    for (int i = 0; i < S.ng; i++) {
        Guard &g = S.g[i];
        g.def = i;
        g.x = r.guards[i].wx[0] * TILE + 128;
        g.y = r.guards[i].wy[0] * TILE + 128;
        uint8_t n = wpN(r.guards[i]);
        g.wp = 1 % n;
        g.st = PATROL;
        g.wake = 0xFF;
        g.type = r.guards[i].n >> 4;
        g.hp = g.type == GT_HEAVY ? 2 : g.type == GT_BOSS ? 3 : 1;
        if (g.type == GT_BOSS) { g.timer = 150; g.base = iatan2(1024 - g.y, 1024 - g.x); }
        setWaypoint(g);
        g.face = n == 1 ? r.guards[i].face : iatan2(g.ty - g.y, g.tx - g.x);
    }
    S.nl = r.nLasers;
    for (int i = 0; i < S.nl; i++) {
        S.lx0[i] = r.lasers[i].x0; S.ly0[i] = r.lasers[i].y0;
        S.lx1[i] = r.lasers[i].x1; S.ly1[i] = r.lasers[i].y1;
    }
    S.nc = r.nCams;
    for (int i = 0; i < S.nc; i++) {
        S.camX[i] = r.cams[i].x * TILE + 128; S.camY[i] = r.cams[i].y * TILE + 128;
        S.camFace[i] = r.cams[i].face;
    }
    S.carry = -1;

    // Items: everything handed out up to this room, refilled each room.
    S.items = 1 << IT_HANDS;
    for (int i = 0; i <= idx; i++) if (ROOMS[i].item) S.items |= 1 << ROOMS[i].item;
    S.ammo[IT_PISTOL] = 3 + districtOf(idx);        // one more dart in Null Harbor
    S.ammo[IT_DECOY] = 2;
    S.ammo[IT_CHAFF] = 2;
    if (S.cardX == 0xFF) S.hasCard = true;          // no keycard here
    if (idx == BOSS_ROOM) { S.ammo[IT_PISTOL] = 9; S.ammo[IT_CHAFF] = 4; }
    S.chaffTimer = 0; S.camo = CAMO_OFF;
    S.equip = IT_HANDS;
    if (r.item) {
        static const char *const NEW[IT_COUNT] = { "", "NEW: KNIFE", "NEW: PISTOL", "NEW: DECOY",
                                                   "NEW: CHAFF", "NEW: CAMO" };
        S.msg = NEW[r.item]; S.msgTimer = 90;
        S.equip = r.item;
    }
}

static void say(const char *m) { S.msg = m; S.msgTimer = 45; }

const char *itemName(uint8_t it) {
    static const char *const N[IT_COUNT] = { "HANDS", "KNIFE", "PISTOL", "DECOY", "CHAFF", "CAMO" };
    return N[it < IT_COUNT ? it : 0];
}

// ---------------------------------------------------------------------------
// Alerts

static void raiseAlert() {
    if (S.alertTimer == 0) { S.alerts++; S.snd |= SND_ALERT; }
    S.alertTimer = ALERT_FRAMES;
    S.lastX = S.p.x; S.lastY = S.p.y;
    for (int i = 0; i < S.ng; i++) {
        Guard &g = S.g[i];
        if (g.st == KO) continue;
        if (g.st != CHASE) { g.mark = 20; g.timer = 12; }   // a moment to react: "!"
        if (g.type == GT_DRONE || g.type == GT_SNIPER || g.type == GT_BOSS) continue;   // they hold their posts
        g.st = CHASE;
    }
}

static bool inView(const Guard &g, int x, int y);
// Active camo: a guard sees you only from close up. Standing still, that's
// everyone; sneaking, only a drone's optics are fooled.
static const int CAMO_VIEW = 300;
static bool seesPlayer(const Guard &g) {
    bool hidden = S.camo == CAMO_STILL || (S.camo == CAMO_SNEAK && g.type == GT_DRONE);
    if (hidden && dist2(S.p.x - g.x, S.p.y - g.y) > (int32_t)CAMO_VIEW * CAMO_VIEW) return false;
    return inView(g, S.p.x, S.p.y);
}

static bool inLaser(int i) {
    int tx = S.p.x >> 8, ty = S.p.y >> 8;
    int x0 = S.lx0[i], x1 = S.lx1[i], y0 = S.ly0[i], y1 = S.ly1[i];
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    return tx >= x0 && tx <= x1 && ty >= y0 && ty <= y1;
}

// ---------------------------------------------------------------------------
// One frame

static void movePlayer(uint8_t held) {
    Player &p = S.p;
    int sx = ((held & 32) ? 1 : 0) - ((held & 16) ? 1 : 0);    // screen right/left
    int sy = ((held & 8) ? 1 : 0) - ((held & 4) ? 1 : 0);      // screen down/up
    p.crouch = (held & 1) != 0;                                // hold A to sneak
    int spd = (p.crouch || S.carry >= 0) ? SNEAK : WALK;
    // The D-pad follows the screen: up is up the screen, so it moves along
    // both world axes at once.
    int wx = sx + sy, wy = sy - sx;
    if (S.aiming) {
        // The D-pad points the laser; it swings round to that way.
        p.moving = false; p.noise = 0;
        if (sx || sy) {
            uint8_t want = iatan2(wy, wx);
            int d = (int8_t)(uint8_t)(want - S.aim);
            S.aim = (uint8_t)(S.aim + (d > 6 ? 6 : d < -6 ? -6 : d));
        }
        p.face = S.aim;
        return;
    }
    int vx, vy;
    if (sx && sy) { vx = wx * spd / 2; vy = wy * spd / 2; }
    else          { vx = wx * spd * 181 / 256; vy = wy * spd * 181 / 256; }
    p.moving = (sx || sy);
    if (p.moving) {
        p.face = iatan2(wy, wx);
        slide(p.x, p.y, vx, vy, PR);
        p.step++;
    }
    p.noise = !p.moving ? 0 : p.crouch ? 90 : 400;
}

static void investigate(Guard &g, int x, int y) {
    if (g.type == GT_SNIPER) {                  // he keeps his post and aims there
        if (!g.mark) { g.mark = 20; S.snd |= SND_HUH; }
        g.base = iatan2(y - g.y, x - g.x);
        return;
    }
    if (g.st != INVESTIGATE) { g.mark = 20; S.snd |= SND_HUH; }
    g.st = INVESTIGATE;
    g.tx = x; g.ty = y;
    g.timer = 0;
}

static bool inView(const Guard &g, int x, int y) {
    int range, fov;
    guardSight(g.type, range, fov);
    if (g.type == GT_DRONE && S.chaffTimer) return false;  // chaff blinds drones too
    int dx = x - g.x, dy = y - g.y;
    if (dist2(dx, dy) > (int32_t)range * range) return false;
    if (angleDiff(iatan2(dy, dx), g.face) > fov) return false;
    return g.type == GT_DRONE || clear(g.x, g.y, x, y);   // a drone sees over walls
}

static bool claimed(int body) {
    for (int i = 0; i < S.ng; i++) if (S.g[i].wake == body) return true;
    return false;
}

// The Archivist: he stands between the pillars and sweeps his gaze; every
// five seconds he blinks to the next one. If his gaze touches you, he has
// read you: caught.
static void bossBlink(Guard &g) {
    const GuardDef &d = ROOMS[S.room].guards[g.def];
    g.wp = (g.wp + 1) % wpN(d);
    g.x = d.wx[g.wp] * TILE + 128; g.y = d.wy[g.wp] * TILE + 128;
    g.base = iatan2(S.p.y - g.y, S.p.x - g.x) + 64;   // he never looks straight at you at first
    g.timer = 150; g.mark = 12;
    S.snd |= SND_HUH;
}

static void guardThink(Guard &g) {
    if (g.mark) g.mark--;
    if (g.st == KO) { g.sees = false; return; }
    if (g.type == GT_BOSS) {
        g.face = (uint8_t)(g.base + fx::isin(g.timer * 3) * 56 / 256);
        g.sees = !g.mark && seesPlayer(g);
        if (g.sees) { S.screen = CAUGHT; S.snd |= SND_CAUGHT; return; }
        if (--g.timer == 0) bossBlink(g);
        return;
    }
    g.sees = seesPlayer(g);
    // A dog smells you close by: camo, behind him or not.
    if (g.type == GT_DOG && dist2(S.p.x - g.x, S.p.y - g.y) < 320 * 320) g.sees = true;
    if (g.sees) raiseAlert();

    // Heard something?
    int ear = g.type == GT_DOG ? S.p.noise * 3 / 2 : S.p.noise;   // (the boss has his own think)
    if (g.st != CHASE && ear && g.type != GT_DRONE &&
        dist2(S.p.x - g.x, S.p.y - g.y) < (int32_t)ear * ear)
        investigate(g, S.p.x, S.p.y);

    if (g.st == PATROL || g.st == LOOK) {
        // A decoy beeping nearby.
        if (S.decoyTimer && dist2(S.decoyX - g.x, S.decoyY - g.y) < (int32_t)DECOY_PULL * DECOY_PULL)
            investigate(g, S.decoyX, S.decoyY);
        // A knocked-out guard in view: go and wake him.
        for (int i = 0; i < S.ng && g.st != INVESTIGATE; i++) {
            const Guard &b = S.g[i];
            if (b.st != KO || &b == &g || claimed(i)) continue;
            if (!inView(g, b.x, b.y)) continue;
            investigate(g, b.x, b.y);
            g.wake = (uint8_t)i;
        }
    }
    // A guard at the decoy breaks it.
    if (S.decoyTimer && dist2(S.decoyX - g.x, S.decoyY - g.y) < 100 * 100) S.decoyTimer = 0;

    switch (g.st) {
    case PATROL:
        if (walkTo(g, g.tx, g.ty, PATROL_SPD)) {
            const GuardDef &d = ROOMS[S.room].guards[g.def];
            g.st = LOOK; g.timer = wpN(d) == 1 ? 120 : 50;
            g.base = wpN(d) == 1 ? d.face : g.face;
        }
        break;
    case LOOK:
        g.face = (uint8_t)(g.base + fx::isin(g.timer * 5) * 48 / 256);
        if (--g.timer == 0) {
            const GuardDef &d = ROOMS[S.room].guards[g.def];
            g.wp = (g.wp + 1) % wpN(d);
            setWaypoint(g);
            g.st = PATROL;
        }
        break;
    case INVESTIGATE:
        if (g.timer == 0) {
            if (walkTo(g, g.tx, g.ty, PATROL_SPD + 3)) { g.timer = 70; g.base = g.face; }
        } else {
            g.face = (uint8_t)(g.base + fx::isin(g.timer * 4) * 64 / 256);
            if (--g.timer == 0) {
                if (g.wake != 0xFF) {                 // wakes the body it found
                    Guard &b = S.g[g.wake];
                    // Only if it's still where he saw it: carry it off and he finds nothing.
                    if (b.st == KO && S.carry != g.wake &&
                        dist2(b.x - g.x, b.y - g.y) < 300 * 300) { b.st = PATROL; b.mark = 30; setWaypoint(b); S.snd |= SND_HUH; }
                    g.wake = 0xFF;
                }
                setWaypoint(g); g.st = PATROL; S.cautionTimer = CAUTION_FRAMES;
            }
        }
        break;
    case CHASE:
        if (S.alertTimer == 0) {                  // gave up
            setWaypoint(g); g.st = PATROL;
            break;
        }
        if (g.timer) {                            // startled: turns to you, then comes
            g.timer--;
            g.face = iatan2(S.lastY - g.y, S.lastX - g.x);
            break;
        }
        if (walkTo(g, S.lastX, S.lastY, CHASE_SPD))
            g.face = (uint8_t)(g.face + 6);       // turn and search
        if (dist2(S.p.x - g.x, S.p.y - g.y) < (int32_t)CATCH * CATCH) {
            S.screen = CAUGHT;
            S.snd |= SND_CAUGHT;
        }
        break;
    }
}

static void knockOut(Guard &g) {
    g.st = KO; g.mark = 0; g.wake = 0xFF;
    S.kos++;
    S.snd |= SND_KO;
}

static bool takedown() {
    for (int i = 0; i < S.ng; i++) {
        Guard &g = S.g[i];
        if (g.st == KO || g.st == CHASE) continue;
        int dx = S.p.x - g.x, dy = S.p.y - g.y;
        if (dist2(dx, dy) > (int32_t)GRAB * GRAB) continue;
        if (g.type == GT_DRONE || g.type == GT_BOSS) continue;  // out of reach
        if (angleDiff(iatan2(dy, dx), g.face) < 72) continue;  // it can see you coming
        if (g.type == GT_HEAVY) { g.face = g.base = iatan2(dy, dx); say("ARMORED"); raiseAlert(); return true; }
        knockOut(g);
        say("TAKEDOWN");
        return true;
    }
    return false;
}

// Bare hands with nobody to grab: pick up a knocked-out guard, or put him down.
static void grabBody() {
    if (S.carry >= 0) { S.carry = -1; S.snd |= SND_PLACE; return; }
    for (int i = 0; i < S.ng; i++) {
        const Guard &g = S.g[i];
        if (g.st != KO) continue;
        if (dist2(g.x - S.p.x, g.y - S.p.y) > 200 * 200) continue;
        S.carry = (int8_t)i;
        S.snd |= SND_PLACE;
        say("DRAGGING");
        return;
    }
}

// The body trails behind you, or is pulled onto your tile where the wall is.
static void dragBody() {
    if (S.carry < 0) return;
    Guard &b = S.g[S.carry];
    if (b.st != KO) { S.carry = -1; return; }
    int cx = fx::icos(S.p.face), sy = fx::isin(S.p.face);
    int x = S.p.x - cx * 120 / 256, y = S.p.y - sy * 120 / 256;
    if (blocked(x, y, 30)) { x = S.p.x; y = S.p.y; }
    b.x = x; b.y = y;
}

// The knife reaches any guard in front of you, chasing or not.
static void knife() {
    S.swishTimer = 6;
    S.snd |= SND_SWISH;
    for (int i = 0; i < S.ng; i++) {
        Guard &g = S.g[i];
        if (g.st == KO) continue;
        int dx = g.x - S.p.x, dy = g.y - S.p.y;
        if (dist2(dx, dy) > (int32_t)KNIFE_REACH * KNIFE_REACH) continue;
        if (angleDiff(iatan2(dy, dx), S.p.face) > 48) continue;
        if (g.type == GT_DRONE || g.type == GT_BOSS) continue; // out of reach
        if (g.type == GT_HEAVY) { g.face = g.base = iatan2(-dy, -dx); say("ARMORED"); raiseAlert(); return; }
        knockOut(g);
        say("KNIFE");
        return;
    }
}

void aimRay(int &ex, int &ey, int &hit) {
    int cx = fx::icos(S.aim), sy = fx::isin(S.aim);
    hit = -1;
    int d = 64;
    for (; d < AIM_RANGE; d += 16) {
        int x = S.p.x + cx * d / 256, y = S.p.y + sy * d / 256;
        if (solidAt(x, y)) break;
        for (int i = 0; i < S.ng; i++) {
            const Guard &g = S.g[i];
            if (g.st == KO) continue;
            if (dist2(g.x - x, g.y - y) < 70 * 70) { hit = i; break; }
        }
        if (hit >= 0) break;
    }
    ex = S.p.x + cx * d / 256;
    ey = S.p.y + sy * d / 256;
}

static void finish();

// A tranquilliser dart, suppressed: a guard close by still hears it.
static void fire() {
    int ex, ey, hit;
    aimRay(ex, ey, hit);
    S.ammo[IT_PISTOL]--;
    S.shotX = ex; S.shotY = ey; S.shotTimer = 4;
    S.snd |= SND_SHOT;
    if (hit >= 0 && S.g[hit].type == GT_BOSS) {
        // He reads the shot before you take it, unless chaff jams him.
        Guard &g = S.g[hit];
        if (!S.chaffTimer) { say("HE SAW IT COMING"); bossBlink(g); }
        else if (--g.hp) { say("HE FELT THAT"); bossBlink(g); }
        else { knockOut(g); finish(); }
    } else if (hit >= 0) {
        Guard &g = S.g[hit];
        if (--g.hp) { say("ARMOR HIT"); investigate(g, S.p.x, S.p.y); }   // a heavy takes two
        else { knockOut(g); say(g.type == GT_DRONE ? "DRONE DOWN" : "TRANQ HIT"); }
    }
    S.p.noise = 200;
}

static void useItem(uint8_t pressed, uint8_t released, uint8_t held) {
    if (S.equip != IT_HANDS) S.carry = -1;
    if (S.equip != IT_PISTOL) S.aiming = false;
    switch (S.equip) {
    case IT_HANDS:  if ((pressed & 2) && (S.carry >= 0 || !takedown())) grabBody(); break;
    case IT_KNIFE:  if (pressed & 2) knife(); break;
    case IT_CHAFF:
        if ((pressed & 2) && S.ammo[IT_CHAFF]) {
            S.ammo[IT_CHAFF]--;
            S.chaffTimer = CHAFF_FRAMES;
            S.snd |= SND_CHAFF; say("CHAFF");
        } else if (pressed & 2) { say("NO CHAFF"); S.snd |= SND_LOCKED; }
        break;
    case IT_DECOY:
        if ((pressed & 2) && S.ammo[IT_DECOY]) {
            S.ammo[IT_DECOY]--;
            // Thrown up to a tile and a half ahead, stopping short of a wall.
            int cx = fx::icos(S.p.face), sy = fx::isin(S.p.face), d = 0;
            while (d < 384 && !blocked(S.p.x + cx * (d + 32) / 256, S.p.y + sy * (d + 32) / 256, 40)) d += 32;
            S.decoyX = S.p.x + cx * d / 256; S.decoyY = S.p.y + sy * d / 256;
            S.decoyTimer = DECOY_FRAMES;
            S.snd |= SND_PLACE;
            say("DECOY SET");
        }
        break;
    case IT_PISTOL:
        if ((pressed & 2) && S.ammo[IT_PISTOL]) { S.aiming = true; S.aim = S.p.face; }
        else if (S.aiming && (released & 2)) { S.aiming = false; fire(); }
        else if (S.aiming && !(held & 2)) S.aiming = false;
        else if ((pressed & 2) && !S.ammo[IT_PISTOL]) { say("NO DARTS"); S.snd |= SND_LOCKED; }
        break;
    }
}

static void finish() {
    S.ghost = S.alerts == 0;
    S.silent = S.kos == 0;
    uint8_t r;
    if (S.alerts == 0) r = S.frames <= ROOMS[S.room].parFrames ? 5 : 4;
    else r = S.alerts == 1 ? 3 : S.alerts == 2 ? 2 : 1;
    S.rank = r;
    S.screen = CLEAR;
    S.snd |= SND_CLEAR;
}

void debugWin() {                           // the debug Z: knock the boss out, room clear
    for (int i = 0; i < S.ng; i++) if (S.g[i].type == GT_BOSS) knockOut(S.g[i]);
    finish();
}

void tick(uint8_t held, uint8_t pressed, uint8_t released) {
    S.snd = 0;
    if (S.frames < 65535) S.frames++;
    if (S.msgTimer) S.msgTimer--;
    if (S.shotTimer) S.shotTimer--;
    if (S.swishTimer) S.swishTimer--;
    if (S.decoyTimer) {
        S.decoyTimer--;
        if (S.decoyTimer % 15 == 0) S.snd |= SND_BEEP;
    }

    movePlayer(held);
    useItem(pressed, released, held);          // B uses what's equipped
    dragBody();

    // Out of chaff or darts, the Archivist drops you a pack where he stands. It
    // takes the keycard's place: his room has none.
    if (S.room == BOSS_ROOM && S.hasCard && (!S.ammo[IT_CHAFF] || !S.ammo[IT_PISTOL])) {
        S.cardX = S.g[0].x >> 8; S.cardY = S.g[0].y >> 8;
        S.hasCard = false;
        say(S.ammo[IT_CHAFF] ? "HE DROPPED DARTS" : "HE DROPPED CHAFF");
    }

    // Camo hides you from everyone while you keep still. Sneaking, it still
    // fools cameras and drones; walking shows you to all of them.
    S.camo = S.equip != IT_CAMO ? CAMO_OFF : !S.p.moving ? CAMO_STILL : S.p.crouch ? CAMO_SNEAK : CAMO_OFF;
    if (S.chaffTimer) S.chaffTimer--;

    // Cameras sweep; one that sees you sounds the alert. Camo fools them;
    // chaff blinds them.
    for (int i = 0; i < S.nc; i++) {
        const CamDef &d = ROOMS[S.room].cams[i];
        S.camFace[i] = (uint8_t)(d.face + fx::isin((int)(S.frames * 2)) * d.amp / 256);
        int dx = S.p.x - S.camX[i], dy = S.p.y - S.camY[i];
        S.camSees[i] = !S.camo && !S.chaffTimer && dist2(dx, dy) < (int32_t)CAM_VIEW * CAM_VIEW &&
                       angleDiff(iatan2(dy, dx), S.camFace[i]) <= CAM_FOV &&
                       clear(S.camX[i], S.camY[i], S.p.x, S.p.y);
        if (S.camSees[i]) raiseAlert();
    }

    // Keycard and exit.
    int cx = S.cardX * TILE + 128, cy = S.cardY * TILE + 128;
    if (!S.hasCard && dist2(S.p.x - cx, S.p.y - cy) < 110 * 110) {
        S.hasCard = true; S.snd |= SND_CARD;
        say("KEYCARD");
        if (S.room == BOSS_ROOM) {
            S.msg = "RESUPPLIED";                  // whichever ran out, or both
            if (!S.ammo[IT_CHAFF]) S.ammo[IT_CHAFF] = 1;
            if (!S.ammo[IT_PISTOL]) S.ammo[IT_PISTOL] = 3;
        }
    }
    if (S.crystX != 0xFF && !S.hasCrystal &&
        dist2(S.p.x - (S.crystX * TILE + 128), S.p.y - (S.crystY * TILE + 128)) < 110 * 110) {
        S.hasCrystal = true; S.snd |= SND_CRYSTAL; say("DATA CRYSTAL");
    }
    bool on = (S.p.x >> 8) == S.exitX && (S.p.y >> 8) == S.exitY;
    if (on && !S.onExit) {
        if (S.hasCard) { finish(); return; }
        say("NEED KEYCARD"); S.snd |= SND_LOCKED;
    }
    S.onExit = on;

    // Lasers: at standing height, so crouching passes under.
    for (int i = 0; i < S.nl; i++)
        if (!S.p.crouch && !S.chaffTimer && inLaser(i)) raiseAlert();

    for (int i = 0; i < S.ng; i++) {
        guardThink(S.g[i]);
        if (S.screen != PLAY) return;
    }

    // The alert winds down once nobody sees you.
    bool seen = false;
    for (int i = 0; i < S.ng; i++) seen |= S.g[i].sees;
    for (int i = 0; i < S.nc; i++) seen |= S.camSees[i];
    if (seen) { S.alertTimer = ALERT_FRAMES; S.lastX = S.p.x; S.lastY = S.p.y; }
    else if (S.alertTimer) {
        if (--S.alertTimer == 0) S.cautionTimer = CAUTION_FRAMES;
        if (S.alertTimer % 15 == 0) S.snd |= SND_BEEP;
    }
    if (S.cautionTimer) S.cautionTimer--;

    bool searching = false;
    for (int i = 0; i < S.ng; i++) searching |= S.g[i].st == INVESTIGATE;
    S.level = S.alertTimer ? ALERT : (searching || S.cautionTimer) ? CAUTION : HIDDEN;
}

const char *rankName(uint8_t r) {
    static const char *const N[] = { "-", "D", "C", "B", "A", "S" };
    return N[r < 6 ? r : 0];
}

}  // namespace game
