"""Makes data/art.bin and src/art/sizes.h from the painters.

    python3 tools/art/build.py

art.bin has one packed block for each 8K page of RAM, from page 96 on. A picture in it is the
painted one XOR the original's: 0xFF or 0xF for each white pixel, and for people and things
3 where the original shows what is behind. src/art/load.c makes the same from the tape.
"""
import hashlib
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
sys.path[:0] = [HERE, os.path.join(ROOT, 'tools', 'map')]
import camp                                                 # noqa: E402
import look                                                 # noqa: E402
import panel                                                # noqa: E402
import people                                               # noqa: E402
import rooms                                                # noqa: E402
import shapes                                               # noqa: E402

PAGE = 8192
STYLES = [rooms.HUT, rooms.HALL, rooms.OFFICE, rooms.QUARTER, rooms.STORE, rooms.CELL]


def nibbles(rows, plain):
    """Rows of 4-bit pixels XOR those of the original."""
    out = bytearray()
    for r, q in zip(rows, plain):
        for x in range(0, len(r), 2):
            out.append((r[x] ^ q[x]) << 4 | r[x + 1] ^ q[x + 1])
    return bytes(out)


def white(rows, v=15):
    return [[v if b else 0 for b in r] for r in rows]


def camp_tiles():
    """The tiles in the order of the original's number, and which of its looks each cell has."""
    raw, p = camp.paint().tobytes(), camp.pixels()
    looks, rank = {}, []
    for ty, row in enumerate(shapes.camp()):
        for tx, n in enumerate(row):
            t = bytes(raw[(ty * 32 + y) * camp.W + tx * 32 + x] ^ (255 if p[ty * 32 + y][tx * 32 + x] else 0)
                      for y in range(32) for x in range(32))
            k = looks.setdefault(n, [])
            if t not in k:
                k.append(t)
            rank.append(k.index(t))
    return b''.join(t for n in sorted(looks) for t in looks[n]), bytes(rank)


def pad(b):
    return b + bytes(-len(b) % PAGE)


def bases():
    """256 pixels to a row, so that a page has 32 whole rows, as on Layer 2."""
    out = b''
    for n in rooms.OUTLINES:
        pic, line = rooms.base(n)
        out += b''.join(bytes(v ^ (255 if w else 0) for v, w in zip(r, q)) + bytes(64) for r, q in zip(pic, line))
    return out


def pieces():
    out = bytearray()
    for n in range(shapes.OBJECTS):
        if n in rooms.OUTLINES or n == 21:
            continue
        pic, line = rooms.piece(n)
        b = bytes(v ^ (255 if w else 0) for r, q in zip(pic, line) for v, w in zip(r, q))
        if len(out) % PAGE + len(b) > PAGE:
            out = bytearray(pad(bytes(out)))
        out += b
    return bytes(out)


def patterns(rows, pic, mask, across, down):
    """A figure as sprites of 16 x 16. Outside its own pixels nothing is XORed."""
    h, w = len(rows), len(rows[0])
    out = b''
    for py in range(down):
        for px in range(across):
            a, b = [], []
            for y in range(py * 16, py * 16 + 16):
                a.append([rows[y][x] if x < w and y < h else look.NOTHING for x in range(px * 16, px * 16 + 16)])
                b.append([(15 if pic[y][x] else 3 if mask[y][x] else 0) if x < w and y < h else 0 for x in range(px * 16, px * 16 + 16)])
            out += nibbles(a, b)
    return out


def small():
    """(the page of small pictures, places in it, the tile of each cell of the panel)"""
    out, at = b'', {}
    at['THINGS'] = 0
    for n in range(16):
        out += patterns(people.thing(n), *shapes.thing(n), 1, 1)
    at['TILES'] = len(out)
    for y in (0, 8):
        for x in (0, 8):
            out += nibbles([[panel.back(x + i, y + j) for i in range(8)] for j in range(8)], white([[0] * 8] * 8))
    done, cells = {}, []
    for c, r, n in shapes.panel_order():
        if panel.PANEL[c, r] != n:                          # another tile goes over it
            cells.append((255, 0))
            continue
        g, rows = panel.static(c, r, n)
        k = g, str(rows)
        if k not in done:
            done[k] = 4 + len(done)
            out += nibbles(rows, white(shapes.panel_tile(n)[0]))
        cells.append((done[k], g))
    at['LETTERS'] = len(out)
    for n in range(37):
        out += nibbles(panel.letter(n), white(shapes.letter(n)))
    at['FLAGS'] = len(out)
    for k in (0, 1):
        out += nibbles(panel.flag(k), white(shapes.bits((0xDA6B, 0xDA29)[k], 3, 25)))
    at['CLAPPERS'] = len(out)
    for k in (0, 1):
        out += nibbles(panel.clapper(k), white(shapes.bits((0xA147, 0xA153)[k], 1, 12)))
    assert len(out) <= PAGE, len(out)
    return out, at, cells


def nine(colours):
    """Colours as the Next has them: RRRGGGBB, then the last bit of blue."""
    return b''.join(bytes((r << 5 | g << 2 | b >> 1, b & 1)) for r, g, b in colours)


def tables(rank, cells):
    out, at = b'', {}

    def add(name, b):
        nonlocal out
        at[name] = len(out)
        out += b
    for i, m in enumerate(look.moods()):
        add('MOOD%d' % i, nine(m + [(0, 0, 0)] * (256 - len(m))))
    names = list(look.GROUPS)
    day = [c for n in names for c in look.group(n)]
    add('SPRITES', nine(day + [look.night(c, .42, .5, .75, (0, 0, .7)) for c in day]))
    add('PANEL', nine([c for g in look.panel_palettes() for c in g]))
    add('RANK', rank)
    add('CELLS', b''.join(bytes((k, g << 4)) for k, g in cells))
    swaps = b''
    for s in STYLES:
        n = next(k for k, v in rooms.STYLE.items() if v is s)
        m = rooms.swap(n)
        swaps += bytes(m[look.FIRST['floor'] + i] for i in range(5)) + bytes(m[look.FIRST['plaster'] + i] for i in range(5))
    add('SWAPS', swaps)
    add('STYLE', bytes(STYLES.index(rooms.STYLE.get(n, rooms.HUT)) for n in range(1, 29)))
    assert len(out) <= PAGE, len(out)
    return out, at


def pack(pages):
    """zx0 of each page, with the packer of z88dk. A page that was packed before comes from build/art."""
    tmp = os.path.join(ROOT, 'build', 'art')
    os.makedirs(tmp, exist_ok=True)
    names = [os.path.join(tmp, hashlib.sha1(b).hexdigest()[:16]) for b in pages]
    new = [(n, b) for n, b in zip(names, pages) if not os.path.exists(n + '.p')]
    for n, b in new:
        with open(n, 'wb') as f:
            f.write(b)
    if new:
        # Z88DK_EXEC is a container that runs, with this folder at the same place
        box = os.environ.get('Z88DK_EXEC')
        run = ['exec', '-w', os.path.realpath(tmp), box] if box else ['run', '--rm', '-v', tmp + ':/w', '-w', '/w', 'z88dk/z88dk:latest']
        subprocess.run(['docker'] + run + ['sh', '-c',
                        'printf "%s\\n" ' + ' '.join(os.path.basename(n) for n, _ in new) +
                        ' | xargs -P 8 -I X sh -c "z88dk-zx0 -f X X.t > /dev/null && mv X.t X.p"'], check=True)
    out = []
    for n in names:
        with open(n + '.p', 'rb') as f:
            out.append(f.read())
    return out


def main():
    tiles, rank = camp_tiles()
    parts = [('CAMP', pad(tiles)), ('BASES', bases()), ('PIECES', pad(pieces()))]
    figures = b''.join(patterns(people.figure(n), *shapes.shape(n), 2, 2) for n in range(38))
    parts.append(('FIGURES', pad(figures)))
    s, at, cells = small()
    parts.append(('SMALL', pad(s)))
    t, at2 = tables(rank, cells)
    parts.append(('TABLES', pad(t)))
    pages, h = [], []
    for name, b in parts:
        h.append('#define PAGE_%s %d' % (name, 96 + len(pages)))
        pages += [b[i:i + PAGE] for i in range(0, len(b), PAGE)]
    h.append('#define PAGE_MASKS %d         /* unpacked masks of what is near. mask.h */' % (96 + len(pages)))
    h.append('#define PAGE_CELLS %d         /* the painted tile of each cell of the camp, 54 x 34 words */' % (97 + len(pages)))
    blocks = pack(pages)
    # the sizes, then the blocks
    head = b''.join(len(b).to_bytes(2, 'little') for b in blocks)
    with open(os.path.join(ROOT, 'data', 'art.bin'), 'wb') as f:
        f.write(head + b''.join(blocks))
    print('largest block', max(map(len, blocks)))
    size = len(head) + sum(map(len, blocks))
    lines = ['/* Written by tools/art/build.py. */', '#ifndef SIZES_H', '#define SIZES_H', '',
             '#define ART_SIZE %dUL' % size, '#define ART_PAGES %d' % len(pages), '#define CAMP_TILES %d' % (len(tiles) // 1024),
             '#define PANEL_CELLS %d' % len(cells), '#define PANEL_TILES %d' % (max(k for k, _ in cells if k < 255) + 1)] + h
    lines += ['#define SMALL_%s 0x%04X' % kv for kv in at.items()] + ['#define TABLE_%s 0x%04X' % kv for kv in at2.items()]
    lines += ['#define INK_FLOOR %d' % look.FIRST['floor'], '#define INK_PLASTER %d' % look.FIRST['plaster'],
              '#define OUTLINES { %s }' % ', '.join(map(str, rooms.OUTLINES)),
              '#define OUTLINE_AT { %s }' % ', '.join('{ %d, %d }' % rooms.place(n) for n in rooms.OUTLINES), '', '#endif', '']
    with open(os.path.join(ROOT, 'src', 'art', 'sizes.h'), 'w') as f:
        f.write('\n'.join(lines))
    print(len(pages), 'pages,', size, 'bytes')


if __name__ == '__main__':
    main()
