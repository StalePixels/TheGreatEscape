"""Paints the rooms: a floor with two walls for each of the five outlines, and the objects.

    python3 tools/art/rooms.py [OUT.png]       a sheet of all rooms

base(n) and piece(n) give pictures as rows of indexes of the world palette.
"""
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import shapes                                               # noqa: E402
from look import CLEAR, FIRST, RAMPS, WORLD, ink, moods, png_palette     # noqa: E402

OUTLINES = (2, 27, 41, 46, 47)
TUNNEL = (0, 3, 4, 6, 7, 12, 14, 17, 18, 20)
WALL = 40

# The ramps for the floor and the walls of each room. The pictures of base() have `floor` and
# `plaster`, and the game changes them for the others.
HUT, HALL, OFFICE, QUARTER, STORE, CELL = ('floor', 'plank'), ('flag', 'stone'), ('floor', 'door'), ('floor', 'plaster'), \
    ('flag', 'plaster'), ('flag', 'cloth')
STYLE = {1: HUT, 2: HUT, 3: HUT, 4: HUT, 5: HUT, 28: HUT, 7: HALL, 8: HALL, 12: HALL, 13: HALL, 16: HALL, 17: HALL, 21: HALL,
         22: HALL, 9: STORE, 10: STORE, 18: STORE, 19: STORE, 20: STORE, 11: OFFICE, 14: QUARTER, 15: QUARTER, 23: QUARTER,
         25: QUARTER, 24: CELL}


def ink_rows(n):
    w, h, t = shapes.obj(n)
    out = [[0] * (w * 8) for _ in range(h * 8)]
    for i, v in enumerate(t):
        if v:
            for y, row in enumerate(shapes.tile_rows(v)):
                out[i // w * 8 + y][i % w * 8:i % w * 8 + 8] = row
    return out


def place(n):
    """Where the rooms have outline n: column and row."""
    for r in STYLE:
        for o, x, y in shapes.room(r)['objects']:
            if o == n:
                return x, y


def base(n):
    """The empty room of outline n, 192 x 128. (picture, the original's white pixels)"""
    col, row = place(n)
    line = [[0] * 192 for _ in range(128)]
    for y, r in enumerate(ink_rows(n)):
        for x, v in enumerate(r):
            if v and y + row * 8 < 128 and x + col * 8 < 192:
                line[y + row * 8][x + col * 8] = 1
    out = [[0] * 192 for _ in range(128)]
    tops = [min((y for y in range(128) if line[y][x]), default=None) for x in range(192)]
    lows = [max((y for y in range(128) if line[y][x]), default=None) for x in range(192)]
    lows = [max((lows[k] for k in (x - 1, x, x + 1) if 0 <= k < 192 and lows[k] is not None), default=None) for x in range(192)]    # its front is dotted
    apex = min((t, x) for x, t in enumerate(tops) if t is not None)[1]
    span = [x for x in range(192) if tops[x] is not None]
    for x in span:
        t, b = tops[x], lows[x]
        for y in range(t, b + 1):
            u, v = (x + 2 * y) // 2, (2 * y - x) // 2       # along the two walls
            near = y - t
            if v % 9 == 0:
                c = 0
            elif (u + v // 9 * 23) % 47 == 0:
                c = 0
            else:
                c = 2 + ((v // 9) % 3 == 1) - (near < 5)
            out[y][x] = ink('floor', c)
        left = x < apex
        for y in range(max(0, t - WALL), t):
            high = t - y
            c = 3 if left else 2
            if high < 5:
                c -= 1
            if high in (5, 6):
                c += 1
            if high == 1:
                c = 0
            if high > WALL - 3:
                c += 1
            out[y][x] = ink('plaster', c)
        if x in (apex, apex + 1):
            for y in range(max(0, t - WALL), t):
                out[y][x] = ink('plaster', 1)
        for y in (t, t + 1):
            if line[y][x]:
                out[y][x] = ink('plaster', 0)
        for y in range(b - 2, min(128, b + 3)):             # the edge of the floor at the front
            if line[y][x]:
                out[y][x] = ink('floor', 4)
    return out, line


# How an object is painted: the ramp for the white, for the dark lines, and what is special.
WOOD, BED, METAL, PANE, SEAT = 'wood', 'bed', 'metal', 'pane', 'seat'
KIND = {1: ('trim', 'timber'), 5: SEAT, 19: SEAT, 8: PANE, 35: PANE, 9: BED, 23: BED, 10: ('timber', 'timber'), 11: ('timber', 'timber'),
        22: ('plank', 'timber'), 25: ('plank', 'timber'), 24: ('locker', 'locker'), 26: ('plank', 'timber'), 42: ('plank', 'timber'),
        28: ('timber', 'timber'), 29: ('timber', 'timber'), 30: ('iron', 'iron'), 31: ('iron', 'iron'), 32: ('timber', 'timber'),
        33: ('steel', 'iron'), 34: ('plank', 'timber'), 36: ('plaster', 'plaster'), 37: ('locker', 'iron'), 43: ('plank', 'timber'),
        44: ('timber', 'timber'), 45: ('plank', 'timber'), 48: ('plank', 'timber'), 49: ('locker', 'locker'), 50: ('locker', 'locker'),
        51: ('timber', 'timber'), 52: ('linen', 'steel'), 53: ('steel', 'iron'), 13: ('timber', 'timber'), 21: ('trim', 'trim')}
DOORS_BACK, DOORS_FRONT = (38, 39, 40), (15, 16)


def outside(p):
    """The dark pixels that one can reach from the edge: there the room shows."""
    h, w = len(p), len(p[0])
    todo = [(x, y) for x in range(w) for y in (0, h - 1)] + [(x, y) for y in range(h) for x in (0, w - 1)]
    seen = set()
    while todo:
        x, y = todo.pop()
        if (x, y) in seen or not (0 <= x < w and 0 <= y < h) or p[y][x]:
            continue
        seen.add((x, y))
        todo += [(x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)]
    return seen


def piece(n):
    """Object n, with CLEAR where the room shows. (picture, the original's white pixels)"""
    p = ink_rows(n)
    h, w = len(p), len(p[0])
    on = lambda x, y: 0 <= x < w and 0 <= y < h and p[y][x]     # noqa: E731
    out = [[CLEAR] * w for _ in range(h)]

    def tall(x, y, need):
        k = 1
        for s in (-1, 1):
            q = y + s
            while on(x, q) and k < need:
                k += 1
                q += s
        return k >= need
    if n in OUTLINES or n == 21:
        return out, p
    if n in TUNNEL:
        ends = [(min((y for y in range(h) if p[y][x]), default=99), max((y for y in range(h) if p[y][x]), default=-1)) for x in range(w)]
        for x in range(w):
            by = [ends[k] for k in range(max(0, x - 3), min(w, x + 4))]
            ys = [min(e[0] for e in by), max(e[1] for e in by)]
            if ys[1] < 0:
                continue
            for y in range(ys[0], ys[1] + 1):
                deep = min(3, (y - ys[0]) // 9)
                if on(x, y):
                    post = tall(x, y, 7) or on(x - 1, y) and on(x + 1, y) and (on(x - 2, y) or on(x + 2, y) or on(x, y - 1))
                    out[y][x] = ink('timber', 4) if post and n != 20 else ink('earth', 4 if n != 20 else 5 - (x + y) % 3)
                else:
                    out[y][x] = ink('earth', 1 if n == 20 else 1 + (deep > 1))
        return out, p
    if n in DOORS_BACK or n in DOORS_FRONT:
        for x in range(w):
            ys = [y for y in range(h) if p[y][x]]
            for y in range(h):
                if on(x, y):
                    out[y][x] = ink('trim', 1) if n in DOORS_BACK else ink('trim', 2)
        if n in DOORS_BACK:                                 # a dark way out
            posts = [x for x in range(w) if tall(x, h * 2 // 3, 18)]
            for x in range(min(posts) + 1, max(posts)):
                top = min(y for y in range(h) if p[y][x])
                foot_l = max(y for y in range(h) if p[y][min(posts)])
                foot_r = max(y for y in range(h) if p[y][max(posts)])
                foot = foot_l + (foot_r - foot_l) * (x - min(posts)) // (max(posts) - min(posts))
                for y in range(top + 1, foot + 1):
                    if not on(x, y):
                        out[y][x] = ink('door', 1 if (x - min(posts)) % 5 else 0)
        return out, p
    kind = KIND[n]
    free = outside(p)
    if kind == PANE:
        for x in range(w):
            ys = [y for y in range(h) if p[y][x]]
            for y in range(ys[0], ys[-1] + 1) if ys else ():
                out[y][x] = ink('trim', 2 if on(x, y - 1) and on(x, y + 1) else 1) if on(x, y) else \
                    ink('glass', 2 if (x * 2 + y) % 24 < 9 else 1)
        return out, p
    for y in range(h):
        for x in range(w):
            if (x, y) in free:
                continue
            up, down = on(x, y - 1), on(x, y + 1)
            lit = 1 if not up else -1 if not down else 0
            if kind == BED:
                if x < 8 and y < 22 or tall(x, y, 9) and (x < 10 or x > w - 6):
                    c = ink('iron', 3 if on(x, y) else 1)
                elif n == 23 and x < 17 and y < 14:
                    c = ink('linen', 2) if on(x, y) and y < 6 else ink('skin', 1 + lit) if on(x, y) else ink('timber', 0)
                elif n == 23:
                    c = ink('blanket', 2 + lit) if on(x, y) else ink('blanket', 0)
                elif x < 17 and y < 13:
                    c = ink('linen', 2 if on(x, y) else 0)
                else:
                    c = ink('linen', 1 + (lit > 0)) if on(x, y) else ink('blanket', 1)
            elif kind == SEAT:
                if y < 7:
                    c = ink('skin', 1 + (lit > 0)) if on(x, y) and y > 1 else ink('timber', 1)
                else:
                    c = ink('glass', 2 + lit) if on(x, y) else ink('glass', 0)     # the blue of the prisoners
                if n == 5 and y > 17:
                    c = ink('plank', 3) if on(x, y) else ink('timber', 0)
            else:
                a, b = kind
                top = len(RAMPS[a]) - 2
                c = ink(a, top + lit) if on(x, y) else ink(b, 0 if a != b else 1)
                if n in (28, 29, 44, 51) and on(x, y) and not (on(x - 1, y) and on(x + 1, y)):
                    c = ink(a, top - 1)
                if n == 37 and 10 < x < 26 and not on(x, y):
                    c = ink('red', 1)
            out[y][x] = c
    return out, p


def swap(n):
    """{index: index} for the floor and the walls of room n."""
    f, w = STYLE.get(n, HUT)
    return {**{FIRST['floor'] + i: ink(f, i + (f == 'flag')) for i in range(5)},
            **{FIRST['plaster'] + i: ink(w, i + {'stone': 2, 'plank': 0, 'door': 0, 'cloth': -1}.get(w, 0)) for i in range(5)}}


def room(n):
    """Room n as the game shows it."""
    out = [[0] * 192 for _ in range(128)]
    for o, cx, cy in shapes.room(n)['objects']:
        if o in OUTLINES:
            m = swap(n)
            out = [[m.get(v, v) for v in r] for r in base(o)[0]]
            continue
        for y, r in enumerate(piece(o)[0]):
            for x, v in enumerate(r):
                if v != CLEAR and cy * 8 + y < 128 and cx * 8 + x < 192:
                    out[cy * 8 + y][cx * 8 + x] = v
    return out


if __name__ == '__main__':
    todo = [n for n in range(1, 53) if n not in (6, 26, 27)]
    seen = {}
    for n in todo:
        seen.setdefault(shapes.room(n)['at'], n)
    todo = list(seen.values())
    sheet = Image.new('P', (7 * 192, 5 * 128))
    sheet.putpalette(png_palette(moods()[3] if '--tunnel' in sys.argv else WORLD))
    for i, n in enumerate(todo[:35]):
        im = Image.new('P', (192, 128))
        im.putdata([v for r in room(n) for v in r])
        sheet.paste(im, (i % 7 * 192, i // 7 * 128))
    sheet.save(sys.argv[1] if len(sys.argv) > 1 else 'build/map/rooms_painted.png')
