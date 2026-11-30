"""Character sprites for Escape from Grid City, as text art.

    python tools/sprites.py            writes Sprites.h and docs/sprites.png

Roles: '.' clear, 'o' outline, 'f' fill, 'h' highlight (face, visor),
'a' accent (bandana, gun). The game colours each role per actor, so one
sprite serves the player and the guards (they have their own sheets for
the helmet and gun). 'front' sprites face down-right on screen, 'back'
ones up-right; the left-facing views are the same sprites mirrored.
Feet are on the bottom row, at column 4.
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)

S = {}

# --- The player: sneaking suit, bandana tails -------------------------------
S["P_FRONT"] = """
...ooo...
..offfo..
aaoffho..
.a.offo..
...ofo...
..offfo..
.offfffo.
.ofofffo.
.ofoffho.
..offfo..
..offfo..
..of.fo..
..of.fo..
..of.of..
.ooo.ooo.
"""
S["P_FRONT_W1"] = """
...ooo...
..offfo..
aaoffho..
.a.offo..
...ofo...
..offfo..
.offfffo.
.ofofffo.
.ofoffho.
..offfo..
..offffo.
.offoofo.
.ofo..ofo
.of...oo.
.oo....oo
"""
S["P_FRONT_W2"] = """
...ooo...
..offfo..
aaoffho..
.a.offo..
...ofo...
..offfo..
.offfffo.
.offfofo.
.ohfffofo
..offfo..
.offffo..
.ofoofo..
ofo..of..
.oo..ofo.
oo....oo.
"""
S["P_BACK"] = """
...ooo...
..offfo..
..offfoaa
..offfo.a
...ofo...
..offfo..
.offfffo.
.offfofo.
.ohfffof.
..offfo..
..offfo..
..of.fo..
..of.fo..
..of.of..
.ooo.ooo.
"""
S["P_BACK_W1"] = """
...ooo...
..offfo..
..offfoaa
..offfo.a
...ofo...
..offfo..
.offfffo.
.offfofo.
.ohfffof.
..offfo..
..offffo.
.offoofo.
.ofo..ofo
.of...oo.
.oo....oo
"""
S["P_BACK_W2"] = """
...ooo...
..offfo..
..offfoaa
..offfo.a
...ofo...
..offfo..
.offfffo.
.ofofffo.
.ofoffho.
..offfo..
.offffo..
.ofoofo..
ofo..of..
.oo..ofo.
oo....oo.
"""
S["P_CROUCH"] = """
.........
.........
.........
.........
...ooo...
..offfo..
aaoffho..
.a.offo..
...ofo...
.offffoo.
.offffho.
.offfoo..
.offffo..
ooffffoo.
oo.ooooo.
"""
S["P_CROUCH_B"] = """
.........
.........
.........
.........
...ooo...
..offfo..
..offfoaa
..offfo.a
...ofo...
.offffoo.
.ohffffo.
..offffo.
.offffo..
ooffffoo.
oo.ooooo.
"""

# --- A guard: helmet with a visor, a rifle across the chest -----------------
S["G_FRONT"] = """
..oooo...
.offffo..
.ofhhho..
..offfo..
...ofo...
..offfo..
.offfffo.
.ofaaaaaa
.ofoffho.
..offfo..
..offfo..
..of.fo..
..of.fo..
..of.of..
.ooo.ooo.
"""
S["G_FRONT_W1"] = """
..oooo...
.offffo..
.ofhhho..
..offfo..
...ofo...
..offfo..
.offfffo.
.ofaaaaaa
.ofoffho.
..offfo..
..offffo.
.offoofo.
.ofo..ofo
.of...oo.
.oo....oo
"""
S["G_FRONT_W2"] = """
..oooo...
.offffo..
.ofhhho..
..offfo..
...ofo...
..offfo..
.offfffo.
.ofaaaaaa
.ohffofo.
..offfo..
.offffo..
.ofoofo..
ofo..of..
.oo..ofo.
oo....oo.
"""
S["G_BACK"] = """
..oooo...
.offffo..
.offffo..
..offfo..
...ofo...
..offfo..
.offfffoa
.offfofaa
.ohfffof.
..offfo..
..offfo..
..of.fo..
..of.fo..
..of.of..
.ooo.ooo.
"""
S["G_BACK_W1"] = """
..oooo...
.offffo..
.offffo..
..offfo..
...ofo...
..offfo..
.offfffoa
.offfofaa
.ohfffof.
..offfo..
..offffo.
.offoofo.
.ofo..ofo
.of...oo.
.oo....oo
"""
S["G_BACK_W2"] = """
..oooo...
.offffo..
.offffo..
..offfo..
...ofo...
..offfo..
.offfffoa
.offfofaa
.ohfffof.
..offfo..
.offffo..
.ofoofo..
ofo..of..
.oo..ofo.
oo....oo.
"""
S["G_KO"] = """
.............
.............
.............
.............
.............
.............
.............
.............
.............
.............
.oooo........
offffoooooo..
ofhhfoffffooo
.oooofofoaaao
.....oo.oo...
"""

# --- The cardboard box (the player inside it) -------------------------------
S["BOX"] = """
...ooooooo.
..offffffoo
.offffffofo
ooooooooffo
ohhhhhhoffo
ohhhohhoffo
ohhhohhoffo
ohhhohhofo.
ohhhhhhoo..
oooooooo...
"""
S["DECOY"] = """
..a..
..o..
ooooo
ofhfo
ooooo
"""

# --- Item icons for the HUD and the item menu (9x7) -------------------------
S["I_HANDS"] = """
.oooooo..
ohohohoo.
ohohohoho
ohhhhhhho
.ohhhhho.
..ooooo..
.........
"""
S["I_KNIFE"] = """
.......oo
......oho
.....oho.
....oho..
.ffoho...
.ffoo....
ff.......
"""
S["I_PISTOL"] = """
.........
oooooooo.
ohhhhhhoo
oohhoooo.
.offo....
.offo....
.ooo.....
"""
S["I_BOX"] = """
ooooooooo
offfhfffo
offfhfffo
ooooooooo
offfhfffo
offfhfffo
ooooooooo
"""
S["DRONE"] = """
oo....oo
.o.oo.o.
..ofho..
...oo...
"""
S["DOG"] = """
.....oo.
o...ofho
.ooooooo
.offffo.
.o.o.o.o
"""
S["DOG_W"] = """
.....oo.
o...ofho
.ooooooo
.offffo.
o.o..o.o
"""
S["I_CHAFF"] = """
...h.h...
..h.o.h..
...ooo...
..offfo..
..ofafo..
..ooooo..
.........
"""
S["I_CAMO"] = """
...o.o...
..o...o..
.o.o.o.o.
..o...o..
.o.o.o.o.
..o...o..
...o.o...
"""
S["I_DECOY"] = """
....o....
....o.a..
..ooooo..
..ofafo..
..offfo..
..ooooo..
.........
"""


# --- The 2x sheet (10x22 people, drawn at 2x zoom) ---------------------------
# Built from shared parts. Roles: o outline, m fill, v highlight (visor, eyes),
# b accent (bandana, helmet stripe), d shade, k dark detail (belt, slit),
# w white (knife swing), r laser, g/G the box's feet (fill/outline).
# Drawn here facing the way the mockups did; 'back' views are mirrored at the
# end so they face up-right like the small sheet's.
def _E(n): return [""] * n
_HF = ["...oooo...", "..ommmmo..", "..bbbbbbb.", "..ommmvvbb", "..ommmmo.b", "...oddo...", "..oommoo.."]
_HB = ["...oooo...", "..ommmmo..", ".bbbbbbb..", "bbommmmo..", "b.ommmmo..", "...oddo...", "..oommoo.."]
_TF = [".ommmmmmo.", ".omdmmmdo.", ".omdmmmdo.", ".omdmmmdo.", ".oodmmmoo.", "..okkkko..", "..ommmmo..", "..ommmmo..", "..omdomdo."]
_TB = [".ommmmmmo.", ".omddddmo.", ".omddddmo.", ".omddddmo.", ".oodddmoo.", "..okkkko..", "..ommmmo..", "..ommmmo..", "..omdomdo."]
_LI = ["..omo.omo.", "..omo.omo.", "..omo.omo.", "..omo.omo.", "..ooo.ooo.", ".oooo.oooo"]
_LA = ["..omo.omo.", ".omo..omo.", ".omo..omo.", "omo....omo", "ooo....ooo", ""]
_LB = ["...omomo..", "...omomo..", "...omomo..", "...omomo..", "..oooooo..", ""]
_CF = _E(7) + ["...oooo...", "..ommmmo..", "..bbbbbbb.", "..ommmvvbb", "..ommmmo.b", "..oommoo..", ".ommmmmmmo",
               ".omdmmmdmo", ".oodmmmdoo", "..okkkko..", ".ommmmmmo.", "omdo..odmo", "omo....omo", "oooo..oooo", ""]
_CB = _E(7) + ["...oooo...", "..ommmmo..", ".bbbbbbb..", "bbommmmo..", "b.ommmmo..", "..oommoo..", ".ommmmmmmo",
               ".omdddddmo", ".oodddddoo", "..okkkko..", ".ommmmmmo.", "omdo..odmo", "omo....omo", "oooo..oooo", ""]
_GH = ["..oooooo..", ".ommmmmmo.", ".ommmmmmo.", ".obbbbvvo.", ".ommmmmmo.", "..oddddo..", ".oommmmoo."]
_GHB = ["..oooooo..", ".ommmmmmo.", ".obbbbbbo.", ".ommmmmmo.", ".ommmmmmo.", "..oddddo..", ".oommmmoo."]
_GT = ["ommmmmmmmo", "omdmmmmdmo", "omdmkkmdmo", "omdmmmmdmo", "oodmmmmdoo", ".okkkkkko.", ".ommmmmmo.", ".ommmmmmo.", ".omdo.odmo"]
_GTB = ["omddddddmo", "omddddddmo", "omddddddmo", "omddddddmo", "ooddddddoo", ".okkkkkko.", ".ommmmmmo.", ".ommmmmmo.", ".omdo.odmo"]
_GLI = [".omo..omo.", ".omo..omo.", ".omo..omo.", ".omo..omo.", ".ooo..ooo.", "oooo..oooo"]
_GLA = [".omo..omo.", "omo....omo", "omo....omo", "omo....omo", "ooo....ooo", ""]
_GLB = ["..omoomo..", "..omoomo..", "..omoomo..", "..omoomo..", ".oooooooo.", ""]
_GKO = ["..oooo................", ".ommmmo.ooooooooooo...", ".obbvmooommmmmmmmmmoo.",
        ".ommmmoommkmmmmmmmmmmo", "..oooo.oooooooooooooo."]
_BOX = ["..oooooooooo..", ".ommmmmmmmmmo.", "oooooooooooooo", "ommmmmmmoddddo", "ommkkkmmoddddo",
        "ommmmmmmoddddo", "ommmmmmmoddddo", "ommmmmmmoddddo", "oooooooooooooo"]


def _put(rows, edits):
    rows = list(rows)
    for y, x, t in edits:
        r = rows[y].ljust(x + len(t), ".")
        rows[y] = r[:x] + "".join(r[x + i] if c == "_" else c for i, c in enumerate(t)) + r[x + len(t):]
    return rows


_KNIFE = [(8, 8, "oooo"), (9, 8, "mmmmovvv"), (10, 8, "oooo"), (5, 12, "ww"), (6, 14, "w"), (7, 15, "w"),
          (8, 16, "w"), (10, 16, "w"), (11, 15, "w"), (12, 14, "w"), (13, 12, "ww")]
_AIM = [(8, 8, "ooooo"), (9, 8, "mmmmkkk"), (10, 8, "oooo.k")]
_DRAG = [(11, 8, "oo"), (12, 8, "mmo"), (13, 9, "mo"), (14, 10, "mo"), (15, 10, "oo")]

# name: (rows, anchor column (the body's middle), mirror?)
BIG = {
    "P_FRONT":     (_HF + _TF + _LI, 5, False),
    "P_FRONT_W1":  (_HF + _TF + _LA, 5, False),
    "P_FRONT_W2":  (_HF + _TF + _LB, 5, False),
    "P_BACK":      (_HB + _TB + _LI, 5, True),
    "P_BACK_W1":   (_HB + _TB + _LA, 5, True),
    "P_BACK_W2":   (_HB + _TB + _LB, 5, True),
    "P_CROUCH":    (_CF, 5, False),
    "P_CROUCH_W1": (_put(_CF, [(18, 0, ".omdo.odmo."), (19, 0, "omo...omo.."), (20, 0, "ooo...ooo..")]), 5, False),
    "P_CROUCH_W2": (_put(_CF, [(18, 0, "..omddmo..."), (19, 0, "..omoomo..."), (20, 0, "..oooooo...")]), 5, False),
    "P_CROUCH_B":  (_CB, 5, True),
    "P_KNIFE":     (_put(_HF + _TF + _LA, _KNIFE), 5, False),
    "P_AIM":       (_put(_HF + _TF + _LI, _AIM), 5, False),
    "P_DRAG_W1":   (_put(_HB + _TB + _LA, _DRAG), 5, True),
    "P_DRAG_W2":   (_put(_HB + _TB + _LB, _DRAG), 5, True),
    "BOX":         (_BOX, 7, False),
    "BOX_PEEK":    (_put(_BOX, [(3, 1, "mkkkkkm"), (4, 1, "mkvkvkm")]), 7, False),
    "BOX_W1":      (_BOX + ["..GgG..GgG....", "..GGG..GGG...."], 7, False),
    "BOX_W2":      (_BOX + ["...GgG..GgG...", "...GGG..GGG..."], 7, False),
    "G_FRONT":     (_GH + _GT + _GLI, 5, False),
    "G_FRONT_W1":  (_GH + _GT + _GLA, 5, False),
    "G_FRONT_W2":  (_GH + _GT + _GLB, 5, False),
    "G_LOOK":      (_put(_GH + _GT + _GLI, [(3, 1, "ovvbbbbo")]), 5, False),
    "G_BACK":      (_GHB + _GTB + _GLI, 5, True),
    "G_BACK_W1":   (_GHB + _GTB + _GLA, 5, True),
    "G_BACK_W2":   (_GHB + _GTB + _GLB, 5, True),
    "G_KO":        (_GKO, 11, False),
    # Null Harbor: a drone (rotors, a body, a red eye) and a dog, side on.
    "DRONE":       (["oooo....oooo", "..o......o..", "..oooooooo..", "...ommmmo...",
                     "..omvvvvmo..", "...ommmmo...", "....o..o...."], 6, False),
    "DOG":         (["...........oo.", "..........omvo", "o.........ommm", ".ooooooooommo.",
                     ".ommmmmmmmmo..", ".omdmmmmmdmo..", "..oo.oo.oo.oo.", "..o..o..o..o.."], 7, False),
    "DOG_W":       (["...........oo.", "..........omvo", "o.........ommm", ".ooooooooommo.",
                     ".ommmmmmmmmo..", ".omdmmmmmdmo..", "..o.oo..o.oo..", ".o...o.o...o.."], 7, False),
}


def big_rows(name):
    r, anchor, mirror = BIG[name]
    cw = max(max(len(l) for l in r), 1)
    half = max(anchor, cw - anchor)          # pad so the anchor is the middle column
    W = 2 * half
    left = half - anchor
    r = [("." * left + l).ljust(W, ".") for l in r]
    if mirror:
        r = [l[::-1] for l in r]
    return r

ORDER = ["P_FRONT", "P_FRONT_W1", "P_FRONT_W2", "P_BACK", "P_BACK_W1", "P_BACK_W2",
         "P_CROUCH", "P_CROUCH_B",
         "G_FRONT", "G_FRONT_W1", "G_FRONT_W2", "G_BACK", "G_BACK_W1", "G_BACK_W2", "G_KO",
         "BOX", "DECOY", "I_HANDS", "I_KNIFE", "I_PISTOL", "I_BOX", "I_DECOY", "I_CHAFF", "I_CAMO", "DRONE", "DOG", "DOG_W"]
ROLE = {".": 0, "o": 1, "f": 2, "h": 3, "a": 4,
        "m": 2, "v": 3, "b": 4, "d": 5, "k": 6, "w": 7, "r": 8, "g": 9, "G": 10}


def rows(name):
    r = [l for l in S[name].strip("\n").split("\n")]
    w = max(len(l) for l in r)
    return [l.ljust(w, ".") for l in r]


def main():
    out = ["// Generated by tools/sprites.py: do not edit by hand.",
           "// Each sprite: width, height, then rows packed two pixels a byte",
           "// (low nibble first); a pixel is a role: 0 clear, 1 outline, 2 fill,",
           "// 3 highlight, 4 accent.",
           "#pragma once", "#include <stdint.h>", ""]
    for n in ORDER:
        r = rows(n)
        w, h = len(r[0]), len(r)
        data = [w, h]
        for line in r:
            px = [ROLE[c] for c in line] + [0]
            for i in range(0, w, 2):
                data.append(px[i] | (px[i + 1] << 4))
        out.append(f"static const uint8_t SPR_{n}[] = {{ " + ", ".join(map(str, data)) + " };")
    out.append("")
    out.append("// The 2x sheet: roles 5 shade, 6 dark detail, 7 white, 8 laser, 9/10 box feet.")
    for n in BIG:
        r = big_rows(n)
        w, h = len(r[0]), len(r)
        data = [w, h]
        for line in r:
            px = [ROLE[c] for c in line] + [0]
            for i in range(0, w, 2):
                data.append(px[i] | (px[i + 1] << 4))
        out.append(f"static const uint8_t SPR2_{n}[] = {{ " + ", ".join(map(str, data)) + " };")
    out.append("")
    open(os.path.join(ROOT, "Sprites.h"), "w").write("\n".join(out) + "\n")

    # Preview: each sprite in player and guard colours, at 1x and 4x.
    pal = {"P": {1: (0x55, 0xFF, 0x88), 2: (0x11, 0x66, 0x33), 3: (0xEE, 0xEE, 0xFF), 4: (0x55, 0xFF, 0x88)},
           "G": {1: (0xFF, 0x33, 0x55), 2: (0x66, 0x11, 0x33), 3: (0xFF, 0xCC, 0x33), 4: (0x55, 0x55, 0x66)},
           "B": {1: (0x55, 0xFF, 0x88), 2: (0x11, 0x66, 0x33), 3: (0x00, 0x33, 0x44), 4: (0x55, 0xFF, 0x88)},
           "D": {1: (0xEE, 0xEE, 0xFF), 2: (0x55, 0x55, 0x66), 3: (0xFF, 0xCC, 0x33), 4: (0xFF, 0x22, 0x33)},
           "I": {1: (0xEE, 0xEE, 0xFF), 2: (0x55, 0x55, 0x66), 3: (0x55, 0xFF, 0xFF), 4: (0xFF, 0x22, 0x33)}}
    sc = 6
    W = sum(len(rows(n)[0]) + 2 for n in ORDER)
    img = Image.new("RGB", (W * sc, 17 * sc + 20), (0, 0, 17))
    x = 0
    for n in ORDER:
        r = rows(n)
        p = pal[n[0]]
        for yy, line in enumerate(r):
            for xx, c in enumerate(line):
                if ROLE[c]:
                    for dy in range(sc):
                        for dx in range(sc):
                            img.putpixel(((x + xx) * sc + dx, (yy + 1) * sc + dy), p[ROLE[c]])
                            # 1x copy underneath
                    img.putpixel((x * sc + xx, 17 * sc + 4 + yy), p[ROLE[c]])
        x += len(r[0]) + 2
    os.makedirs(os.path.join(ROOT, "docs"), exist_ok=True)
    img.save(os.path.join(ROOT, "docs", "sprites.png"))

    # The 2x sheet, at 5x.
    bp = {"P": {1: (0x55, 0xFF, 0x88), 2: (0x33, 0xBB, 0x55), 3: (0xEE, 0xEE, 0xFF), 4: (0x55, 0xFF, 0xFF),
                5: (0x11, 0x66, 0x33), 6: (0x00, 0x22, 0x33), 7: (0xFF, 0xFF, 0xFF), 8: (0xFF, 0x22, 0x33)},
          "G": {1: (0xFF, 0x33, 0x55), 2: (0x66, 0x11, 0x33), 3: (0xFF, 0xCC, 0x33), 4: (0x55, 0x55, 0x66),
                5: (0x00, 0x22, 0x33), 6: (0x00, 0x22, 0x33)},
          "B": {1: (0x55, 0xFF, 0x88), 2: (0x11, 0x66, 0x33), 3: (0xEE, 0xEE, 0xFF), 5: (0x00, 0x33, 0x44),
                6: (0x00, 0x22, 0x33), 9: (0x33, 0xBB, 0x55), 10: (0x55, 0xFF, 0x88)}}
    sc = 5
    names = list(BIG)
    W = sum(len(big_rows(n)[0]) + 2 for n in names)
    img = Image.new("RGB", (W * sc, 24 * sc), (0, 0, 17))
    x = 0
    for n in names:
        r = big_rows(n)
        p = bp.get(n[0], bp["G"])
        top = 23 - len(r)
        for yy, line in enumerate(r):
            for xx, c in enumerate(line):
                v = ROLE[c]
                if v:
                    for dy in range(sc):
                        for dx in range(sc):
                            img.putpixel(((x + xx) * sc + dx, (top + yy) * sc + dy), p.get(v, (255, 0, 255)))
        x += len(r[0]) + 2
    img.save(os.path.join(ROOT, "docs", "sprites2x.png"))


main()
