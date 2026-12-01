"""docs/cart.png, Escape from Grid City's picture in the CHGame's visual menu
(the CHGame repo's docs/cover-art.md). `chgame boxart` redraws it; edit this,
not the PNG.

THE BRIEF
  A data crystal hangs over the grid at night, and a guard's cone is
  sweeping toward the operative crouched at its edge. You read "stealth"
  from the cone and the crouch, "crystal" from the one big lit thing in
  the middle, and "Grid City" from the wireframe blocks and the title.

  - Title: ESCAPE FROM over GRID CITY, blocky techno capitals drawn here
    at their own size (no font enlarged), ice to sky blue with an indigo
    extrusion, a black outline and shadow. One row band is torn sideways
    with red and cyan fringes: the in-game title's glitch.
  - The crystal: a wireframe octahedron with lit facets, its upper-left
    edge in the rainbow colour (it turns through the colour wheel on the
    device), a dithered purple glow, and its glitching scanline shadow on
    the grid below.
  - The city: the game's own isometric grid and wireframe blocks, low at
    the back so the title sits on calm night.
  - The operative (the game's 2x crouch sprite, at 1x) at the lower left,
    the guard (2x sprite) at the right with his yellow cone on the floor.

  Palette (11 own + cream, grey, black, red; rainbow on one edge):
    ice sky indigo           the title's own: nothing else uses them
    navy                     the night, dark faces
    grid wtop edge           floor lines, block tops, block edges
    pur0 pur1                the crystal, its glow and shadow
    green                    the operative
    yellow                   the cone, the guard's visor
"""
import numpy as np
from PIL import Image

W = H = 128
COL = {
    "black": "#000000", "cream": "#FFF4D6", "grey": "#808080", "red": "#D62020", "rainbow": "#FF00FF",
    "navy": "#0C0C2E", "grid": "#0E5A66", "wtop": "#164A5A", "edge": "#55F0FF",
    "pur0": "#4C1C86", "pur1": "#C868FF", "green": "#50FF80", "yellow": "#FFC830",
    "ice": "#E8FAFF", "sky": "#6EC8FF", "indigo": "#3A2C9C",
}


class Pic:
    def __init__(self):
        self.p = np.full((H, W), "black", dtype=object)

    def px(self, x, y, c):
        x, y = int(round(x)), int(round(y))
        if 0 <= x < W and 0 <= y < H:
            self.p[y, x] = c

    def line(self, x0, y0, x1, y1, c, dots=False):
        x0, y0, x1, y1 = (int(round(v)) for v in (x0, y0, x1, y1))
        dx, dy = abs(x1 - x0), -abs(y1 - y0)
        sx, sy = (1 if x0 < x1 else -1), (1 if y0 < y1 else -1)
        e = dx + dy
        while True:
            if not dots or (x0 + y0) & 1:
                self.px(x0, y0, c)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * e
            if e2 >= dy:
                e += dy; x0 += sx
            if e2 <= dx:
                e += dx; y0 += sy

    def poly(self, pts, c, dither=False, phase=0):
        """Fill a polygon (screen points), every pixel or a checker."""
        pts = np.asarray(pts, float)
        y0, y1 = int(np.floor(pts[:, 1].min())), int(np.ceil(pts[:, 1].max()))
        for y in range(max(y0, 0), min(y1 + 1, H)):
            xs = []
            n = len(pts)
            for i in range(n):
                (ax, ay), (bx, by) = pts[i], pts[(i + 1) % n]
                if (ay <= y + 0.5 < by) or (by <= y + 0.5 < ay):
                    xs.append(ax + (y + 0.5 - ay) * (bx - ax) / (by - ay))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                for x in range(int(np.ceil(a - 0.5)), int(np.floor(b - 0.5)) + 1):
                    if not dither or (x + y + phase) & 1 == 0:
                        self.px(x, y, c)

    def image(self):
        rgb = np.zeros((H, W, 3), np.uint8)
        for name, hx in COL.items():
            m = self.p == name
            rgb[m] = [int(hx[i:i + 2], 16) for i in (1, 3, 5)]
        return Image.fromarray(rgb, "RGB")


# ---------------------------------------------------------------------------
# The isometric stage: tiles 24 x 12, a height level 6 px.

TW, TH, LV = 24, 12, 6
OX, OY = 64, 50


def iso(x, y, z=0):
    return OX + (x - y) * TW / 2, OY + (x + y) * TH / 2 - z * LV


def floor(pic):
    for k in range(-4, 13):
        for a, b in (((k, -4), (k, 12)), ((-4, k), (12, k))):
            (x0, y0), (x1, y1) = iso(*a), iso(*b)
            # far lines dotted (atmosphere), near lines solid
            pic.line(x0, y0, x1, y1, "grid", dots=(k <= 1))


def block(pic, x, y, h, w=1, d=1):
    """A wireframe block on tiles x..x+w, y..y+d, h levels high."""
    t = [iso(x, y, h), iso(x + w, y, h), iso(x + w, y + d, h), iso(x, y + d, h)]
    b = [iso(x + w, y, 0), iso(x + w, y + d, 0), iso(x, y + d, 0)]
    pic.poly([t[3], t[2], b[1], b[2]], "navy")              # front-left face
    pic.poly([t[1], t[2], b[1], b[0]], "black")             # front-right face
    pic.poly([t[1], t[2], b[1], b[0]], "navy", dither=True)
    pic.poly(t, "wtop")                                      # top
    for a, c in ((t[0], t[1]), (t[1], t[2]), (t[2], t[3]), (t[3], t[0]),
                 (t[1], b[0]), (t[2], b[1]), (t[3], b[2]), (b[0], b[1]), (b[1], b[2])):
        pic.line(*a, *c, "edge")


# ---------------------------------------------------------------------------
# The crystal: an octahedron turned and tipped toward us, lit from the top left.

def crystal(pic, cx, cy, r, top, bot, spin=0.42, tilt=0.38):
    v = [np.array([np.cos(spin + k * np.pi / 2) * r, 0.0, np.sin(spin + k * np.pi / 2) * r]) for k in range(4)]
    v += [np.array([0.0, -top, 0.0]), np.array([0.0, bot, 0.0])]
    c, s = np.cos(tilt), np.sin(tilt)
    v = [np.array([p[0], p[1] * c - p[2] * s, p[1] * s + p[2] * c]) for p in v]   # tip toward the camera
    scr = [(cx + p[0], cy + p[1]) for p in v]
    light = np.array([-0.6, -0.7, -0.4]); light /= np.linalg.norm(light)
    faces = [(k, (k + 1) % 4, 4) for k in range(4)] + [((k + 1) % 4, k, 5) for k in range(4)]
    vis = []
    for f in faces:
        a, b, d = (v[i] for i in f)
        n = np.cross(b - a, d - a); n /= np.linalg.norm(n)
        if n[2] < 0:                                         # facing us (z toward the viewer is negative)
            vis.append((f, float(np.dot(n, light))))
    # glow: a dithered halo
    halo = [(cx + np.cos(t) * (r + 7), cy + np.sin(t) * (top + bot) / 2 * 1.05 - (top - bot) / 2)
            for t in np.linspace(0, 2 * np.pi, 28, endpoint=False)]
    pic.poly(halo, "pur0", dither=True)
    for f, lit in vis:
        col = "pur1" if lit > 0.35 else "pur0" if lit > -0.2 else "navy"
        pic.poly([scr[i] for i in f], col)
        if lit > 0.75:                                       # the face catching the key: a cream streak
            a, b, d = (np.array(scr[i]) for i in f)
            m = (a + b + d) / 3
            pic.line(*(m * 0.6 + d * 0.4), *(m * 0.7 + a * 0.3), "cream")
    edges = set()
    for f, _ in vis:
        for i in range(3):
            edges.add(tuple(sorted((f[i], f[(i + 1) % 3]))))
    for a, b in edges:
        top_left = scr[a][0] + scr[b][0] < 2 * cx and min(scr[a][1], scr[b][1]) < cy - 2
        pic.line(*scr[a], *scr[b], "rainbow" if (4 in (a, b) and top_left) else "pur1" if 4 in (a, b) else "edge")
    pic.px(scr[4][0], scr[4][1] - 1, "cream")               # the tip's glint
    for gx, gy in ((cx - r - 4, cy - top + 6), (cx + r + 3, cy + 2)):
        for dx, dy in ((0, 0), (-1, 0), (1, 0), (0, -1), (0, 1)):
            pic.px(gx + dx, gy + dy, "cream" if (dx, dy) == (0, 0) else "pur1")


def glitch_shadow(pic, cx, cy, r):
    """The crystal's scanline shadow on the grid, caught mid-glitch."""
    tear = {-3: 2, 1: -2, 3: 1}
    for k, dy in enumerate(range(1 - r // 2, r // 2, 2)):
        w = r - 2 * abs(dy)
        sx = cx - w + tear.get(dy, 0)
        if dy in tear:
            pic.px(sx - 1, cy + dy, "red"); pic.px(sx - 2, cy + dy, "red")
        pic.line(sx, cy + dy, sx + 2 * w, cy + dy, "pur0" if k % 2 else "pur1")
    pic.line(cx + r + 2, cy + 1, cx + r + 13, cy + 1, "edge", dots=True)   # a slice running out along the grid


# ---------------------------------------------------------------------------
# The game's 2x sprites (Sprites.h), drawn at 1x.

def sheet_sprite(name):
    import pathlib
    import re
    src = (pathlib.Path(__file__).resolve().parents[1] / "Sprites.h").read_text()
    m = re.search(r"\b%s\[\]\s*=\s*\{([^}]*)\}" % name, src)
    vals = [int(t) for t in m.group(1).replace("\n", " ").split(",") if t.strip()]
    w, h, data = vals[0], vals[1], vals[2:]
    stride = (w + 1) // 2
    return [[(data[r * stride + (c >> 1)] >> ((c & 1) * 4)) & 15 for c in range(w)] for r in range(h)]


def sprite(pic, name, x, y, remap, flip=False):
    rows = sheet_sprite(name)
    h, w = len(rows), len(rows[0])
    for r in range(h):
        for c in range(w):
            role = rows[r][c]
            if role and remap.get(role):
                pic.px(x - w // 2 + (w - 1 - c if flip else c), y - h + 1 + r, remap[role])


PLAYER = {1: "green", 2: "grid", 3: "cream", 4: "edge", 5: "grid", 6: "navy", 7: "cream", 8: "red", 9: "grid", 10: "green"}
GUARD = {1: "red", 2: "navy", 3: "yellow", 4: "grey", 5: "navy", 6: "navy", 7: "cream", 8: "red"}


# ---------------------------------------------------------------------------
# The title: blocky techno capitals, 11 x 16, 3 px strokes, cut corners.

def letter(ch):
    m = np.zeros((16, 11), bool)
    R = lambda x0, y0, x1, y1: m.__setitem__((slice(y0, y1 + 1), slice(x0, x1 + 1)), True)
    if ch == "G":
        R(0, 3, 2, 12); R(2, 0, 10, 2); R(2, 13, 10, 15); R(8, 8, 10, 13); R(5, 7, 10, 9)
    elif ch == "R":
        R(0, 0, 2, 15); R(0, 0, 8, 2); R(0, 6, 8, 8); R(8, 2, 10, 6)
        for i in range(7):
            R(4 + i * 6 // 6 + i // 2, 9 + i, 6 + i // 2 + i * 6 // 6, 9 + i)
    elif ch == "I":
        R(4, 0, 6, 15); R(1, 0, 9, 2); R(1, 13, 9, 15)
    elif ch == "D":
        R(0, 0, 2, 15); R(0, 0, 7, 2); R(0, 13, 7, 15); R(8, 3, 10, 12)
        R(7, 1, 8, 3); R(7, 12, 8, 14)
    elif ch == "C":
        R(0, 3, 2, 12); R(2, 0, 10, 2); R(2, 13, 10, 15)
    elif ch == "T":
        R(0, 0, 10, 2); R(4, 0, 6, 15)
    elif ch == "Y":
        for i in range(8):
            R(i * 4 // 8, i, i * 4 // 8 + 2, i); R(10 - i * 4 // 8 - 2, i, 10 - i * 4 // 8, i)
        R(4, 7, 6, 15); R(3, 7, 7, 8)
    # cut the outer corners (D and R keep their square left side)
    corners = ((10, 0, -1, 1), (10, 15, -1, -1)) if ch in "DR" else \
              ((0, 0, 1, 1), (10, 0, -1, 1), (0, 15, 1, -1), (10, 15, -1, -1))
    for (cx, cy, sx, sy) in corners:
        for k in range(2):
            for j in range(2 - k):
                m[cy + sy * j, cx + sx * k] = False
    if ch in "GC":                                           # the round side: a bigger cut
        for j in range(3):
            for k in range(3 - j):
                m[j, k] = False; m[15 - j, k] = False
        m[3, 0] = m[12, 0] = True
        m[2, 1] = m[13, 1] = True
    return m


SMALL = {  # 5 x 7, 1 px strokes, for ESCAPE FROM
    "E": ["#####", "#....", "#....", "####.", "#....", "#....", "#####"],
    "S": [".####", "#....", "#....", ".###.", "....#", "....#", "####."],
    "C": [".####", "#....", "#....", "#....", "#....", "#....", ".####"],
    "A": [".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#"],
    "P": ["####.", "#...#", "#...#", "####.", "#....", "#....", "#...."],
    "F": ["#####", "#....", "#....", "####.", "#....", "#....", "#...."],
    "R": ["####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#"],
    "O": [".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###."],
    "M": ["#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#"],
}


def word_mask(text, gap=2, space=5):
    cols = []
    for i, ch in enumerate(text):
        if ch == " ":
            cols.append(np.zeros((16, space), bool))
            continue
        cols.append(letter(ch))
        if i < len(text) - 1 and text[i + 1] != " ":
            cols.append(np.zeros((16, gap), bool))
    return np.concatenate(cols, axis=1)


def small_mask(text):
    cols = []
    for ch in text:
        cols.append(np.zeros((7, 4), bool) if ch == " " else np.array([[c == "#" for c in r] for r in SMALL[ch]]))
        cols.append(np.zeros((7, 1), bool))
    return np.concatenate(cols[:-1], axis=1)


def shift(m, dx, dy):
    out = np.zeros_like(m)
    h, w = m.shape
    out[max(dy, 0):h + min(dy, 0), max(dx, 0):w + min(dx, 0)] = m[max(-dy, 0):h - max(dy, 0), max(-dx, 0):w - max(dx, 0)]
    return out


def title(pic):
    # ESCAPE FROM, small, sky with an indigo drop
    sm = small_mask("ESCAPE FROM")
    x0 = (W - sm.shape[1]) // 2
    for y, x in zip(*np.nonzero(sm)):
        pic.px(x0 + x + 1, 5 + y + 1, "indigo")
    for y, x in zip(*np.nonzero(sm)):
        pic.px(x0 + x, 5 + y, "sky")

    big = word_mask("GRID CITY", space=8)
    pad = 4
    m = np.zeros((16 + 2 * pad, big.shape[1] + 2 * pad), bool)
    m[pad:pad + 16, pad:pad + big.shape[1]] = big
    ext = shift(m, 1, 1) | shift(m, 2, 2)                    # the extrusion
    allm = m | ext
    out = (shift(allm, 1, 0) | shift(allm, -1, 0) | shift(allm, 0, 1) | shift(allm, 0, -1)) & ~allm
    shadow = shift(allm | out, 1, 2) & ~(allm | out)
    X0, Y0 = (W - m.shape[1]) // 2 + 1, 16 - pad
    TEAR = (10, 11)                                            # the torn band: rows of the letters
    def put(mask, col_of):
        for y, x in zip(*np.nonzero(mask)):
            r = y - pad
            dx = 2 if r in TEAR else 0
            pic.px(X0 + x + dx, Y0 + y, col_of(r, x, y))
    put(shadow, lambda r, x, y: "navy")
    put(out, lambda r, x, y: "black")
    put(ext & ~m, lambda r, x, y: "indigo")
    def face(r, x, y):
        return "ice" if r < 8 else "sky"
    put(m, face)
    # the tear's fringes: red on the left of the shifted band, cyan where it left
    for r in TEAR:
        y = pad + r
        xs = np.nonzero(m[y])[0]
        if len(xs):
            pic.line(X0 + xs[0] - 3, Y0 + y, X0 + xs[0] + 1, Y0 + y, "red")
            pic.line(X0 + xs[-1] + 4, Y0 + y, X0 + xs[-1] + 8, Y0 + y, "edge")
    # a glint on the G's top and the Y's arm
    for gx, gy in ((X0 + pad + 3, Y0 + pad), (X0 + m.shape[1] - pad - 2, Y0 + pad)):
        pic.px(gx, gy, "cream"); pic.px(gx - 1, gy, "cream")
    pic.line(X0 + 10, Y0 + m.shape[0] + 1, X0 + m.shape[1] - 10, Y0 + m.shape[0] + 1, "indigo", dots=True)


# ---------------------------------------------------------------------------

def draw():
    pic = Pic()
    # the night: navy at the top, dithered down into black
    for y in range(0, 60):
        for x in range(W):
            t = y / 60
            if t < 0.45 or (t < 0.8 and (x + y) & 1) or (t < 1 and (x + y) % 4 == 0 and y & 1):
                pic.px(x, y, "navy")
    floor(pic)
    # the city: low at the back, taller at the sides, back to front
    for (x, y, h, w, d) in sorted([(0, -2, 4, 1, 1), (-2, 0, 4, 1, 1), (2, -3, 3, 1, 1), (-3, 2, 3, 1, 1),
                                   (5, -1, 6, 1, 2), (-1, 5, 6, 2, 1), (6, 3, 2, 1, 1)],
                                  key=lambda b: b[0] + b[1]):
        block(pic, x, y, h, w, d)
    # the guard's cone on the floor, from the right toward the middle
    gx, gy = iso(5.6, 3.0)
    ca, cb = iso(3.2, 4.6), iso(4.6, 5.9)
    pic.poly([(gx, gy), ca, cb], "yellow", dither=True)
    pic.line(gx, gy, *ca, "yellow"); pic.line(gx, gy, *cb, "yellow"); pic.line(*ca, *cb, "yellow")
    # the crystal over the middle tile, its shadow below
    sx, sy = iso(3.5, 3.5)
    glitch_shadow(pic, sx, sy, 11)
    crystal(pic, sx, sy - 34, 13, 20, 15)
    sprite(pic, "SPR2_G_FRONT", gx, gy + 1, GUARD, flip=True)
    px, py = iso(2.3, 6.1)
    pic.poly([(px - 6, py + 1), (px + 6, py + 1), (px, py - 1)], "grid")   # contact shadow
    sprite(pic, "SPR2_P_CROUCH", px, py, PLAYER)
    title(pic)
    # keep the edges dark: the outer pixel black, the next one navy at most
    for y in range(H):
        for x in range(W):
            if x in (0, W - 1) or y in (0, H - 1):
                pic.p[y, x] = "black"
            elif (x in (1, W - 2) or y in (1, H - 2)) and pic.p[y, x] not in ("black", "navy"):
                pic.p[y, x] = "navy"
    return pic.image()


if __name__ == "__main__":
    import pathlib
    out = pathlib.Path(__file__).resolve().parents[1] / "docs" / "cart.png"
    draw().save(out)
    print(out)
