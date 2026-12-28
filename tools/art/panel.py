"""Paints the panel: the wall behind it, the wire, the medals, the bell, the pole, the letters
and the flag, as tiles of 8 x 8 with 16 colours.

    python3 tools/art/panel.py [OUT.png]
"""
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import shapes                                               # noqa: E402
from look import NOTHING, panel_palettes, rgb               # noqa: E402

WIRE, MEDAL, POLE, THING, WHITE, YELLOW, GREY, GREEN, RED = range(9)
WINDOW = (7, 2, 23, 16)         # on the original's screen, in cells


def back(x, y):
    """The wall behind the panel, at a pixel of the original's screen. It repeats every 16."""
    x, y = x & 15, y & 15
    return 0 if y % 8 == 7 or (x + (y >> 3) * 8) % 16 == 15 else 2 if y % 8 == 0 else 1


def static(col, row, n):
    """(group, rows) of tile n of the panel, which stands at a cell."""
    pic, colour = shapes.panel_tile(n)
    ink = colour & 7
    near = {}
    for (c, r), t in PANEL.items():
        if abs(c - col) < 2 and abs(r - row) < 2:
            for y, line in enumerate(shapes.panel_tile(t)[0]):
                for x, v in enumerate(line):
                    near[c * 8 + x, r * 8 + y] = v
    group = POLE if col < 5 else MEDAL if row > 17 and col > 18 and n > 30 else WIRE
    ramp = {(POLE, 7): (4, 5, 6), (POLE, 4): (7, 8, 9), (MEDAL, 3): (4, 5, 6), (MEDAL, 7): (7, 8, 9), (MEDAL, 6): (10, 11, 12),
            (MEDAL, 5): (13, 13, 14), (MEDAL, 4): (15, 15, 15), (WIRE, 4): (11, 12, 13), (WIRE, 6): (4, 5, 6)}[group, ink]
    if group == WIRE and (n >= 70 or row in (0, 1, 18, 19) and (col < 7 or col > 29) or n in (1, 3, 6, 8, 13, 15, 10, 12)):
        ramp = (7, 8, 9) if ink == 6 else ramp
    out = []
    for y in range(8):
        line = []
        for x in range(8):
            px, py = col * 8 + x, row * 8 + y
            if not pic[y][x]:
                line.append(back(px, py) if (px, py - 1) not in near or not near[px, py - 1] else 0)
            else:
                lit = not near.get((px - 1, py)) or not near.get((px, py - 1))
                dark = not near.get((px + 1, py)) or not near.get((px, py + 1))
                line.append(ramp[2] if lit and not dark else ramp[0] if dark and not lit else ramp[1])
        out.append(line)
    return group, out


PANEL = shapes.panel()


def letter(n):
    return [[(4 if y < 3 else 5 if y < 6 else 6) if v else NOTHING for v in line] for y, line in enumerate(shapes.letter(n))]


def flag(k):
    """Two pictures of the flag, 24 x 25, with NOTHING around it."""
    pic = shapes.bits((0xDA6B, 0xDA29)[k], 3, 25)
    out = [[NOTHING] * 24 for _ in range(25)]
    for x in range(24):
        ys = [y for y in range(25) if pic[y][x]]
        if not ys:
            continue
        for y in range(ys[0], ys[-1] + 1):
            wave = (x * 2 + y + k * 6) % 24
            out[y][x] = (6 if wave > 17 else 5) if pic[y][x] else 4
            if y == ys[0]:
                out[y][x] = 7
    return out


def clapper(k):
    """The clapper of the bell, 8 x 12, at column 14 row 20 and on. k: 1 when it strikes."""
    pic = shapes.bits((0xA147, 0xA153)[k], 1, 12)
    return [[(9 if x < 5 else 8) if pic[y][x] else back(112 + x, 160 + y) for x in range(8)] for y in range(12)]


if __name__ == '__main__':
    pal = panel_palettes()
    im = Image.new('RGB', (320, 256))

    def put(rows, group, x0, y0):
        for y, r in enumerate(rows):
            for x, v in enumerate(r):
                if v != NOTHING:
                    im.putpixel((x0 + x, y0 + y), rgb(pal[group][v]))
    for y in range(256):
        for x in range(320):
            if not (88 <= x < 272 and 48 <= y < 176):
                im.putpixel((x, y), rgb(pal[WIRE][back(x, y)]))
    for (c, r), n in PANEL.items():
        g, rows = static(c, r, n)
        put(rows, g, 32 + c * 8, 32 + r * 8)
    for i in range(37):
        put(letter(i), WHITE if i < 16 else YELLOW, 100 + i % 16 * 8, 60 + i // 16 * 10)
    put(flag(0), GREEN, 48, 60)
    put(flag(1), RED, 48, 100)
    put(clapper(1), WIRE, 32 + 14 * 8, 32 + 160)
    im.resize((960, 768), 0).save(sys.argv[1] if len(sys.argv) > 1 else 'build/map/panel_painted.png')
    tiles = {(g, tuple(map(tuple, r))) for g, r in (static(c, r, n) for (c, r), n in PANEL.items())}
    print(len(tiles), 'tiles')
