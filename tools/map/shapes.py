"""The pictures of the original, decoded from its memory. A picture is a list of rows of 0 and 1.

The camp is put together from large tiles, a room from objects. All other tools read the
pictures from here.
"""
from memory import memory

M = memory()


def word(a):
    return M[a] | M[a + 1] << 8


def bits(a, width, height):
    """A picture of width bytes, rows from the top."""
    return [[M[a + y * width + (x >> 3)] >> (7 - (x & 7)) & 1 for x in range(width * 8)] for y in range(height)]


CAMP_W, CAMP_H = 54, 34


def camp_tile(n, i):
    """The address of small tile i (0 to 15) of large tile n."""
    base = 0x8590 if n < 45 else 0x90F8 if 139 <= n < 204 else 0x8A18
    return base + 8 * M[0x5B00 + 16 * n + i]


def large(n):
    rows = [[0] * 32 for _ in range(32)]
    for i in range(16):
        for y, r in enumerate(bits(camp_tile(n, i), 1, 8)):
            rows[(i >> 2) * 8 + y][(i & 3) * 8:(i & 3) * 8 + 8] = r
    return rows


def camp():
    """The numbers of the large tiles, by rows."""
    return [list(M[0xBCEE + CAMP_W * y:0xBCEE + CAMP_W * (y + 1)]) for y in range(CAMP_H)]


OBJECTS = 54


def obj(n):
    """(width, height, tiles) of an object of a room."""
    a = word(0x7095 + 2 * n)
    w, h = M[a], M[a + 1]
    a += 2
    out = []
    while len(out) < w * h:
        b = M[a]
        if b == 0xFF and M[a + 1] != 0xFF:
            c = M[a + 1]
            t = M[a + 2]
            out += [t] * (c & 127) if c >= 128 else [t + i for i in range(c & 15)]
            a += 3
        else:
            a += 2 if b == 0xFF else 1
            out.append(b)
    return w, h, out[:w * h]


def room(n, at=None):
    """The parts of room n, as a dict. at: its address."""
    a = at or word(0x6BAD + 2 * (n - 1))
    r = {'at': a, 'size': M[a]}
    k = M[a + 1]
    a += 2
    r['boxes'] = [tuple(M[a + 4 * i:a + 4 * i + 4]) for i in range(k)]
    a += 4 * k
    r['masks'] = list(M[a + 1:a + 1 + M[a]])
    a += 1 + M[a]
    r['objects'] = [tuple(M[a + 1 + 3 * i:a + 4 + 3 * i]) for i in range(M[a])]
    r['end'] = a + 1 + 3 * M[a]
    return r


def room_tiles(n):
    """24 x 16 numbers of tiles."""
    t = [[0] * 24 for _ in range(17)]
    for o, x, y in room(n)['objects']:
        w, h, tiles = obj(o)
        for i, v in enumerate(tiles):
            if v and y + i // w < 17:
                t[y + i // w][x + i % w] = v
    return t[:16]


def tile_rows(n):
    return bits(0x9768 + 8 * n, 1, 8)


def shape(n):
    """(picture, mask) of person n of 38. In the mask, 1 is what is behind."""
    a = 0xCE22 + 6 * n
    w, h = M[a] - 1, M[a + 1]
    return bits(word(a + 2), w, h), bits(word(a + 4), w, h)


def thing(n):
    a = 0xDD7D + 6 * n
    w, h = 2, M[a + 1]
    return bits(word(a + 2), w, h), bits(word(a + 4), w, h)


def mask(n):
    """(width, tiles) of mask n of 30."""
    a = word(0xEBC5 + 2 * n)
    end = min([word(0xEBC5 + 2 * i) for i in range(30) if word(0xEBC5 + 2 * i) > a] + [0xEA7C])
    w = M[a]
    a += 1
    out = []
    while a < end:
        if M[a] & 128:
            out += [M[a + 1]] * (M[a] & 127)
            a += 2
        else:
            out.append(M[a])
            a += 1
    return w, out


def panel_tile(n):
    """(picture, colour) of a tile of the panel."""
    a = 0x7F00 + 9 * n
    return bits(a, 1, 8), M[a + 8]


def panel_order():
    """The tiles of the panel in the order that the original draws them: (column, row, tile)."""
    out, a = [], 0xF076
    for _ in range(18):
        s = word(a)
        k = M[a + 2]
        x, y = s & 31, (s >> 8 & 0x18) + (s >> 5 & 7)
        for i in range(k & 127):
            out.append((x, y + i, M[a + 3 + i]) if k & 128 else (x + i, y, M[a + 3 + i]))
        a += 3 + (k & 127)
    return out


def panel():
    """{(column, row): tile}. A later tile goes over an earlier one."""
    return {(x, y): n for x, y, n in panel_order()}


def letter(n):
    return bits(0xA69E + 8 * n, 1, 8)


def objects_ok():
    """The objects with data that ends where another object, or what is after them, starts."""
    starts = {word(0x7095 + 2 * n) for n in range(OBJECTS)} | {0x7612}
    out = []
    for n in range(OBJECTS):
        a = word(0x7095 + 2 * n)
        left = M[a] * M[a + 1]
        a += 2
        while left > 0:
            if M[a] == 0xFF and M[a + 1] != 0xFF:
                left -= M[a + 1] & (127 if M[a + 1] >= 128 else 15)
                a += 3
            else:
                left -= 1
                a += 2 if M[a] == 0xFF else 1
        if a in starts:
            out.append(n)
    return out
