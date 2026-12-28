"""Paints the people, the stove, the crate and the things, in 16 colours each.

    python3 tools/art/people.py [OUT.png]       a sheet, the original beside each

figure(n), thing(n): rows of 0 to 15. 3 is no colour. look.GROUPS has the colours.
"""
import os
import sys

from PIL import Image

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import shapes                                               # noqa: E402
from look import NOTHING, group, rgb                        # noqa: E402

GROUP = ['movable'] * 2 + ['prisoner'] * 12 + ['dog'] * 8 + ['guard'] * 8 + ['chief'] * 8


def figure(n):
    pic, mask = shapes.shape(n)
    h, w = len(pic), len(pic[0])
    kind = GROUP[n]
    pose = n - {'movable': 0, 'prisoner': 2, 'dog': 14, 'guard': 22, 'chief': 30}[kind]
    out = [[NOTHING] * w for _ in range(h)]

    def on(x, y):
        return 0 <= x < w and 0 <= y < h and pic[y][x]
    for y in range(h):
        row = [x for x in range(w) if on(x, y)]
        for x in range(w):
            if not on(x, y) and mask[y][x]:
                continue
            white = on(x, y)
            inside = row and row[0] < x < row[-1]
            lit = 1 if white and not on(x - 1, y) else -1 if white and not on(x + 1, y) else 0
            if n == 0:                                      # the stove
                fire = 9 <= y <= 13 and 5 <= x <= 10
                c = (6 + (lit > 0)) if fire and white else 4 + (lit > 0) if white else 0 if not inside else 2
            elif n == 1:                                    # the crate
                c = (11 if y < 11 else 10 if x < 12 else 9) if white else 8
            elif kind == 'dog':
                back = y < h * .45
                c = (4 if lit <= 0 else 5) if white and back else (5 if lit <= 0 else 6) if white else 1 if not inside else 8
            elif kind == 'prisoner' and pose >= 8:          # he crawls
                head = x >= w - 9 if pose >= 10 else x <= 9 and y < 8
                if pose >= 10:
                    head = x > 14 and y > 5 or x > 16
                if white:
                    c = (4 + (lit > 0)) if head and y > 3 else 8 + lit if x < 17 else 8 + lit
                    if y > h - 4:
                        c = 11 + lit
                else:
                    c = 7 if inside else 1
            else:
                away = pose < 4
                if y < 7:
                    cap = y < (3 if kind != 'prisoner' else 2)
                    if white:
                        c = 6 if away and y < 5 or cap else 4 + (lit > 0)
                        if cap and kind == 'chief' and y == 2:
                            c = 15 if not away else 6
                        if cap and lit > 0 and kind != 'prisoner':
                            c = 9
                    else:
                        c = 6 if inside and kind == 'prisoner' else 1
                elif y < h * .58 or kind == 'chief' and y < h * .8:
                    c = 8 + lit if white else 7 if inside else 1
                    if kind != 'prisoner' and white and y == int(h * .52):
                        c = 13
                elif y < h - 4:
                    c = 11 + lit if white else 10 if inside else 1
                else:
                    c = 13 if white and lit <= 0 else 2 if white and kind == 'prisoner' else 1
            out[y][x] = c
    if kind in ('prisoner', 'guard', 'chief') and pose < 8:
        # hands: the outermost white of the sleeves
        for y in range(int(h * .5), int(h * .62)):
            row = [x for x in range(w) if on(x, y)]
            if row and row[-1] - row[0] > 7:
                out[y][row[0]] = 4
    return out


# snips, shovel, lockpick, papers, torch, bribe, uniform, food, poison, three keys, parcel, radio, purse, compass
THING = [(4, 1), (4, 6), (4, 1), (13, 15), (10, 1), (7, 6), (12, 11), (8, 6), (12, 11), (10, 6), (9, 15), (12, 11), (8, 6), (2, 1),
         (8, 6), (9, 15)]


def thing(n):
    pic, mask = shapes.thing(n)
    h, w = len(pic), len(pic[0])
    a, b = THING[n]
    out = [[NOTHING] * w for _ in range(h)]
    for y in range(h):
        row = [x for x in range(w) if pic[y][x]]
        for x in range(w):
            if pic[y][x]:
                c = a
                if n == 1:
                    c = 7 if x > 6 else 4               # the handle is wood
                if n == 12 and (x in (7, 8) or y in (6, 7) and x < 8):
                    c = 10                              # the string of the parcel
                if n == 13 and y < 7:
                    c = 5
                if n == 4 and x < 5:
                    c = 9
                if n == 6 and y < 5:
                    c = 11
                if n == 8 and y < 4:
                    c = 5
                if n == 15 and 5 < x < 10:
                    c = 5
                if y == 0 or not pic[y - 1][x]:
                    c = {4: 5, 7: 8, 10: 10, 12: 12, 2: 4, 13: 5}.get(c, c)
            elif mask[y][x]:
                continue
            else:
                c = b if row and row[0] < x < row[-1] else 0
            out[y][x] = c
    return out


if __name__ == '__main__':
    sheet = Image.new('RGB', (19 * 28, 5 * 34), (110, 90, 70))

    def put(rows, colours, x0, y0):
        for y, r in enumerate(rows):
            for x, v in enumerate(r):
                if v != NOTHING:
                    sheet.putpixel((x0 + x, y0 + y), rgb(colours[v]))
    for n in range(38):
        put(figure(n), group(GROUP[n]), n % 19 * 28, n // 19 * 34)
        pic, mask = shapes.shape(n)
    for n in range(16):
        put(thing(n), group('thing'), n * 28, 72)
    sheet.resize((sheet.width * 3, sheet.height * 3), 0).crop((0, 0, 1596, 280)).save(sys.argv[1] if len(sys.argv) > 1 else 'build/map/people_painted.png')
