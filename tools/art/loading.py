"""Paints the loading screen in art/loading/screen.png, over the original's from tools/masks.py png."""
import os
import sys

from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from memory import memory                                   # noqa: E402
from look import rgb                                        # noqa: E402

M = memory()
SKY = [(0, 0, 0), (0, 0, 1), (0, 0, 2), (1, 0, 2), (1, 1, 3), (2, 1, 3), (3, 1, 3), (4, 2, 2), (5, 3, 1)]
RAMPS = {2: [(2, 0, 0), (4, 0, 0), (6, 1, 0), (7, 3, 0), (7, 5, 1), (7, 7, 4)],
         4: [(0, 2, 1), (1, 3, 2), (3, 5, 3), (5, 7, 5)], 6: [(3, 2, 0), (5, 3, 0), (7, 5, 1), (7, 7, 4)],
         5: [(0, 2, 3), (1, 4, 5), (3, 6, 7), (6, 7, 7)], 7: [(4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)],
         1: [(1, 1, 4), (2, 3, 6), (4, 5, 7), (6, 7, 7)]}


def pixel(x, y):
    a = 0x4000 + ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) + (x >> 3)
    on = M[a] >> (7 - (x & 7)) & 1
    c = M[0x5800 + (y >> 3) * 32 + (x >> 3)]
    return (c & 7) if on else (c >> 3 & 7)


def main():
    colours, first = list(SKY), {}
    for k, r in RAMPS.items():
        first[k] = len(colours)
        colours += r
    grid = [[pixel(x, y) for x in range(256)] for y in range(192)]

    def castle(x):
        """The height of the dark castle on the horizon."""
        if x >= 172:
            return 7 if x < 214 else 5              # the land behind
        h = 12 + (16 if x < 60 else 0) + (30 if 30 <= x < 46 else 0) + (10 if 60 <= x < 150 else 0) + (22 if x >= 150 else 0)
        return h - (3 if x // 4 % 2 else 0)
    im = Image.new('P', (256, 192))
    pal = []
    for c in colours:
        pal += rgb(c)
    im.putpalette(pal + [0] * (768 - len(pal)))
    for y in range(192):
        for x in range(256):
            v = grid[y][x]
            if not v:
                c = min(len(SKY) - 1, max(0, (y - 24) * len(SKY) // 168))
                if y >= 192 - castle(x):
                    c = 0
            else:
                r = RAMPS[v]
                up = y == 0 or grid[y - 1][x] != v
                left = x == 0 or grid[y][x - 1] != v
                down = y == 191 or grid[y + 1][x] != v
                if v == 2:                                  # the title: gold at the top, dark at the foot
                    line = (y - 54) if y < 80 else (y - 84)
                    c = max(0, min(5, 4 - line // 6)) + (1 if up and left else 0)
                    c = min(c, 5)
                else:
                    c = 3 if up and left else 0 if down and not up else 2 if up else 1
                    c = min(c, len(r) - 1)
                c += first[v]
            im.putpixel((x, y), c)
    im.save(os.path.join(ROOT, 'art', 'loading', 'screen.png'))


if __name__ == '__main__':
    main()
