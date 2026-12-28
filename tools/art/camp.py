"""Paints the camp: the whole map at once, as indexes of the world palette.

    python3 tools/art/camp.py [OUT.png]

The regions below are the surfaces of the buildings, in pixels of the map. The lines and the
marks come from the original's own pixels, which are read from the tape.
"""
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'map'))
import shapes                                               # noqa: E402
from look import WORLD, ink, png_palette                    # noqa: E402

W, H = shapes.CAMP_W * 32, shapes.CAMP_H * 32
NONE, GRASS, COURT, YARD, WALL_L, WALL_R, SLATE, FLAT, ROOF, ROOF_BACK, HUT_L, HUT_R, GATE, WALK, CABIN, LEGS, FENCE = range(17)


def pixels():
    p = [[0] * W for _ in range(H)]
    tiles = {}
    for ty, row in enumerate(shapes.camp()):
        for tx, n in enumerate(row):
            t = tiles.setdefault(n, shapes.large(n))
            for y in range(32):
                p[ty * 32 + y][tx * 32:tx * 32 + 32] = t[y]
    return p


# --- the surfaces ------------------------------------------------------------------------

# The foot of the castle's walls inside the camp, from left to right. L faces down and left.
FOOT = [((128, 316), (320, 220), WALL_R), ((320, 220), (384, 252), WALL_L), ((384, 252), (448, 220), WALL_R),
        ((448, 220), (512, 252), WALL_L), ((512, 252), (832, 94), WALL_R), ((832, 94), (1282, 319), WALL_L),
        ((1282, 446), (1728, 669), WALL_L)]
HIGH = 235                      # so high is the castle, then its roof starts


def regions():
    area = Image.new('L', (W, H), GRASS)
    d = ImageDraw.Draw(area)
    up = [[0] * W for _ in range(H)]        # the height over the foot of a wall
    # the ground
    d.polygon([(128, 316), (320, 220), (384, 252), (448, 220), (512, 252), (832, 94), (1282, 319), (1282, 446),
               (1600, 605), (1024, 893), (512, 637), (352, 470), (96, 335)], fill=COURT)
    d.polygon([(96, 815), (352, 688), (768, 895), (512, 1022)], fill=YARD)
    lift = {}

    def wall(a, b, kind, high, steps=True):
        for x in range(a[0], min(b[0], W)):
            foot = a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0])
            for y in range(max(0, int(foot - high)), min(H, int(foot) + 1)):
                area.putpixel((x, y), kind)
                up[y][x] = int(foot) - y
    # the castle, with its roof behind the walls
    for a, b, kind in FOOT[1:]:
        for x in range(a[0], min(b[0], W)):
            foot = int(a[1] + (b[1] - a[1]) * (x - a[0]) / (b[0] - a[0]))
            for y in range(0, max(0, foot - HIGH)):
                area.putpixel((x, y), SLATE)
        wall(a, b, kind, HIGH)
    # the low wall at the back with its walk
    wall((128, 316), (320, 220), WALL_R, 58)
    d.polygon([(128, 222), (320, 126), (320, 166), (128, 262)], fill=WALK)
    # the wall to the gate
    wall((64, 415), (352, 559), WALL_L, 97)
    # the left tower
    wall((0, 383), (64, 415), WALL_L, 161)
    for x in range(64, 128):
        for y in range(254 - (x - 64) // 2, 318 + (x - 64) // 2):
            area.putpixel((x, y), WALL_R)
            up[y][x] = 415 - (x - 64) // 2 - y
    d.polygon([(0, 222), (64, 192), (127, 222), (64, 253)], fill=FLAT)
    d.polygon([(64, 318), (96, 318), (352, 446), (352, 462)], fill=WALK)
    # the gatehouse
    wall((352, 574), (480, 637), WALL_L, 159)
    wall((480, 637), (544, 605), WALL_R, 159)
    d.polygon([(352, 415), (416, 385), (543, 448), (480, 477)], fill=FLAT)
    d.polygon([(400, 527), (447, 550), (447, 574), (416, 590), (400, 582)], fill=GATE)
    d.polygon([(384, 591), (400, 583), (416, 591), (447, 575), (464, 583), (464, 630), (352, 640)], fill=GRASS)
    d.polygon([(384, 530), (400, 527), (400, 583), (384, 591)], fill=WALL_R)
    # the huts
    for i in range(3):
        x, y = 192 * i, 96 * i

        def at(*p):
            return [(a + x, b + y) for a, b in p]
        d.polygon(at((577, 417), (832, 289), (864, 280), (608, 409)), fill=ROOF_BACK)
        d.polygon(at((577, 418), (608, 410), (640, 449), (640, 506), (577, 474)), fill=HUT_L)
        d.polygon(at((641, 449), (896, 321), (896, 378), (641, 506)), fill=HUT_R)
        d.polygon(at((608, 409), (864, 280), (896, 320), (640, 449)), fill=ROOF)
    # the fences: only their own pixels are metal
    fence = Image.new('L', (W, H), 0)
    f = ImageDraw.Draw(fence)
    for a, b in (((496, 634), (1024, 893)), ((1024, 893), (1600, 605)), ((96, 815), (352, 688)), ((352, 688), (464, 632)),
                 ((352, 688), (768, 895)), ((96, 815), (512, 1022)), ((512, 1022), (768, 895)), ((768, 895), (1024, 1022)),
                 ((1024, 1022), (1728, 670))):
        f.polygon([(a[0], a[1] - 70), (b[0], b[1] - 70), b, a], fill=FENCE)
    # the watchtowers
    for x, y in ((1024, 756), (1408, 562), (256, 594), (512, 882)):
        f.polygon([(x - 35, y + 14), (x, y - 4), (x + 35, y + 14), (x + 35, y + 42), (x, y + 60), (x - 35, y + 42)], fill=CABIN)
        f.polygon([(x - 32, y + 43), (x, y + 61), (x + 32, y + 43), (x + 32, y + 122), (x, y + 140), (x - 32, y + 122)], fill=LEGS)
    return area, fence, up


def openings(p, area, up):
    """The windows and doors of the castle: two upright white posts at one height along the
    wall. {pixel: 'window' or 'door'} for all pixels between them."""
    a = area.load()
    posts, out, own = [], {}, set()
    for x in range(W):
        y = 0
        while y < H:
            if not (p[y][x] and a[x, y] in (WALL_L, WALL_R)):
                y += 1
                continue
            y0 = y
            while y < H - 1 and (p[y][x] or p[y + 1][x] and p[y - 1][x]) and a[x, y] in (WALL_L, WALL_R):
                y += 1
            if 8 <= y - y0 <= 64:
                posts.append((x, y0, y, a[x, y0]))
    for x, y0, y1, k in posts:
        for x2, z0, z1, k2 in posts:
            d = x2 - x
            fall = -d // 2 if k == WALL_R else d // 2
            if k2 != k or not 17 <= d <= 42 or abs(z1 - y1 - fall) > 4:
                continue
            cut = y0 % 32 == 0 or z0 % 32 == 0          # its top is not in the original
            if not cut and (min(y1 - y0, z1 - z0) < 14 or abs((z1 - z0) - (y1 - y0)) > 5 or abs(z0 - y0 - fall) > 4):
                continue
            if cut and (max(y1 - y0, z1 - z0) < 14 or up[y1 - 1][x] < 60 or y0 // 32 != z0 // 32 or y0 % 32 > 1 or z0 % 32 > 1):
                continue
            blank = wide = 0
            for q in range(x, x2 + 1):
                blank = 0 if any(p[r][q] for r in range(max(y0, z0) + 2, y1 - 4 + min(0, fall))) else blank + 1
                wide = max(wide, blank)
            if wide > 5:
                continue
            if cut:
                foot = y1
                for q in range(x, x2 + 1):
                    r1 = y1 + fall * (q - x) // d
                    r0 = min(y0, z0)
                    for r in range(r1 - 50, r1):
                        if 0 <= r < H and a[q, r] == k:
                            out[q, r] = 'window'
                            if r < r0 and (p[r0 + 2][q] or r < r1 - 46):
                                own.add((q, r))
                continue
            inside = [(q, r) for q in range(x, x2 + 1) for r in range(y0 + fall * (q - x) // d, y1 + fall * (q - x) // d)]
            white = sum(p[r][q] for q, r in inside)
            if white < .45 * len(inside) or white > .93 * len(inside):
                continue
            low = up[y1 - 1][x]
            for q in inside:
                if out.get(q) != 'window':
                    out[q] = 'door' if low < 14 and y1 - y0 > 30 else 'window'
    return out, own


def brick(x, y, kind):
    """1 on the joints of the stones of a wall."""
    v = y + (x // 2 if kind == WALL_R else -(x // 2))
    row = v // 8
    return v % 8 == 0 or (x + (row & 1) * 8) % 16 == 0


def paint():
    p = pixels()
    area, fence, up = regions()
    a, f = area.load(), fence.load()
    hole, own = openings(p, area, up)
    empty = [[not any(any(p[ty * 32 + y][tx * 32:tx * 32 + 32]) for y in range(32)) for tx in range(W >> 5)] for ty in range(H >> 5)]
    out = Image.new('P', (W, H))
    out.putpalette(png_palette(WORLD))
    o = out.load()

    def on(x, y):
        return 0 <= x < W and 0 <= y < H and p[y][x]

    def near(x, y, dx, dy):
        """The same inside one large tile, so that its picture is the same everywhere."""
        return (x + dx) >> 5 == x >> 5 and (y + dy) >> 5 == y >> 5 and p[y + dy][x + dx]

    def tall(x, y):
        n = 1
        for s in (-1, 1):
            k = y + s
            while on(x, k) and n < 14:
                n += 1
                k += s
        return n >= 12
    for y in range(H):
        for x in range(W):
            k, w = a[x, y], p[y][x]
            fk = f[x, y]
            if fk == CABIN:
                c = ink('timber', 4 + (tall(x, y)) if w else 1 + (x % 64 >= 32))
                if w and y % 2 == 0 and not tall(x, y):
                    c = ink('timber', 3)
            elif w and fk == LEGS:
                c = ink('timber', 4 if tall(x, y) else 2) if (tall(x, y) or on(x - 1, y) and on(x + 1, y)) else ink('steel', 2)
            elif w and fk == FENCE and k in (GRASS, COURT, YARD):
                c = ink('steel', 4) if tall(x, y) else ink('steel', 2)
            elif k in (GRASS, COURT, YARD):
                if empty[y >> 5][x >> 5]:                   # the original has nothing here
                    u = (x & 31) * 7 + (y & 31) * 13 + (x & 31) * (y & 31)
                    w = u % 23 == 0
                name, base = {GRASS: ('grass', 1), COURT: ('court', 1), YARD: ('yard', 1)}[k]
                if w:
                    c = ink(name, base + 2 + ((x ^ y) >> 1 & 1))
                elif near(x, y, 0, -1) or near(x, y, 1, -1):
                    c = ink(name, base - 1)
                else:
                    c = ink(name, base + ((x >> 3) + (y >> 2) & 1 if near(x, y, -1, 0) or near(x, y, 0, 1) else 0))
            elif k in (WALL_L, WALL_R):
                high = up[y][x]
                shade = 4 - (k == WALL_L) - (high > 150)
                kind = hole.get((x, y))
                if kind == 'window':
                    c = ink('trim', 1 - (high > 168)) if w or (x, y) in own else ink('glass', 0 if x & 2 else 1)
                elif kind == 'door':
                    c = ink('timber', 3) if w else ink('timber', 0)
                elif w:
                    c = ink('stone', shade + 3) if high < 14 or tall(x, y) else ink('stone', shade + 2)
                else:
                    c = ink('stone', shade - 1 if brick(x, y, k) else shade)
                    if high < 4:
                        c = ink('stone', shade - 1)
            elif k == SLATE:
                v = y - x // 2 if x > 832 else y + x // 2
                c = ink('slate', 0 if v % 8 == 0 else 1 + (v // 8 + x // 16 & 1))
                if w:
                    c = ink('stone', 2)
            elif k == FLAT:
                c = ink('stone', 7) if tall(x, y) or (on(x - 1, y) and on(x + 1, y)) and w else ink('stone', 5) if w else ink('stone', 3)
            elif k == WALK:
                c = ink('stone', 7) if w and on(x - 1, y) and on(x + 1, y) else ink('stone', 5) if w else ink('stone', 4)
            elif k == ROOF:
                c = ink('roof', 4 if w else 2)
                if w and (on(x - 1, y) and on(x + 1, y)):
                    c = ink('roof', 5)
            elif k == ROOF_BACK:
                c = ink('roof', 2 if w else 1)
                if w and on(x, y - 1) and on(x, y + 1):
                    c = ink('roof', 5)
            elif k in (HUT_L, HUT_R):
                base = 1 if k == HUT_L else 2
                if w:
                    thick = tall(x, y) or on(x - 1, y) and on(x + 1, y) and (on(x, y - 1) or on(x, y + 1))
                    c = ink('trim', 2 if k == HUT_R else 1) if thick else ink('plank', base + 2)
                else:
                    v = y - x // 2 if k == HUT_L else y + x // 2
                    c = ink('plank', base - (v % 4 == 0))
            elif k == GATE:
                c = ink('timber', 4 if w else 1)
            o[x, y] = c
    # the panes of the huts, and their doors
    for i in range(3):
        dx, dy = 192 * i, 96 * i
        for x0, y0 in ((672, 453), (736, 421), (800, 389)):
            for x in range(x0, x0 + 32):
                for y in range(y0 - 2 - (x - x0) // 2, y0 + 24 - (x - x0) // 2):
                    if not p[y + dy][x + dx]:
                        o[x + dx, y + dy] = ink('glass', 2 if (x - x0 + y) % 13 > 8 else 1)
        for x in range(834, 848):
            for y in range(376 - (x - 834) // 2, 410 - (x - 834) // 2):
                if not p[y + dy][x + dx]:
                    o[x + dx, y + dy] = ink('door', 2)
        for x in range(603, 617):
            for y in range(454 + (x - 603) // 2, 486 + (x - 603) // 2):
                if not p[y + dy][x + dx]:
                    o[x + dx, y + dy] = ink('door', 1)
    return out


if __name__ == '__main__':
    out = paint()
    out.save(sys.argv[1] if len(sys.argv) > 1 else 'build/map/camp_painted.png')
    raw = out.tobytes()
    parts = {}
    camp = shapes.camp()
    for ty in range(shapes.CAMP_H):
        for tx in range(shapes.CAMP_W):
            t = b''.join(raw[(ty * 32 + y) * W + tx * 32:(ty * 32 + y) * W + tx * 32 + 32] for y in range(32))
            parts.setdefault((camp[ty][tx], t), len(parts))
    print(len(parts), 'large tiles')
    import collections
    n = collections.Counter(k[0] for k in parts)
    print(n.most_common(24))
    use = collections.Counter(sum(camp, []))
    print([(k, use[k]) for k, v in n.most_common(24)])
