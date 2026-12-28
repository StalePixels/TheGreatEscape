"""Makes map.json: every item of the tape with its place in the file.

    python3 tools/map/items.py

places.txt has where things start. The pictures come from the tables of the original.
"""
import json
import os

import memory
import shapes

HERE = os.path.dirname(os.path.abspath(__file__))
TAPE = [(0, 21, 'basic-header'), (21, 230, 'basic'), (251, 21, 'loader-header'), (272, 1774, 'loader'), (2046, 22, 'loader-part'),
        (2068, 3, 'screen-head'), (8983, 1, 'screen-check'), (8984, 7, 'data-3-head'), (13595, 3, 'data-3-end'), (13598, 6, 'loader-byte'),
        (13604, 8, 'loader-bytes'), (13612, 3, 'data-1-head'), (43615, 4, 'data-1-end'), (49559, 4, 'data-2-end'), (50365, 1, 'data-4-check')]


def pieces(a, b):
    """The places in the file of the addresses from a to before b."""
    out = []
    while a < b:
        at = memory.offset(a)
        n = 1
        while a + n < b and memory.offset(a + n) == at + n:
            n += 1
        out.append({'file': 1, 'offset': at, 'length': n})
        a += n
    return out


def places():
    with open(os.path.join(HERE, 'places.txt')) as f:
        rows = [x.split() for x in f if x.strip() and x[0] != '#']
    return [(int(a, 16), k, i) for a, k, i in rows]


def pictures():
    """(id, address, width in bytes, height, what uses it) of each picture of people and things, once."""
    out, seen = [], set()
    for table, count, group in ((0xCE22, 38, 'people'), (0xDD7D, 16, 'things')):
        for n in range(count):
            a = table + 6 * n
            w = shapes.M[a] - (group == 'people') if group == 'people' else 2
            for k, name in ((2, 'picture'), (4, 'mask')):
                at = shapes.word(a + k)
                h = shapes.M[a + 1]
                if at not in seen:
                    seen.add(at)
                    out.append(('%s/%s%d' % (group, name, n), at, w, h, 'the table at 0x%04X, entry %d' % (table, n)))
    return out


def main():
    things = [{'id': 'tape/' + i, 'kind': 'tape', 'pieces': [{'file': 1, 'offset': o, 'length': n}]} for o, n, i in TAPE]
    things.append({'id': 'loading/screen', 'kind': 'screen', 'pieces': [{'file': 1, 'offset': 2071, 'length': 6912}], 'address': '0x4000'})
    things.append({'id': 'tape/under-others', 'kind': 'unused', 'pieces': [{'file': 1, 'offset': 13595 - 2 + 2, 'length': 0}]})
    things.pop()
    rows = places()
    ends = [a for a, _, _ in rows[1:]] + [0xFF82]
    for (a, kind, i), b in zip(rows, ends):
        b = min(b, 0xFAE0 if a < 0xFAE0 else 0xFF82)
        if a < b:
            things.append({'id': i, 'kind': kind, 'pieces': pieces(a, b), 'address': '0x%04X' % a})
    for i, a, w, h, by in pictures():
        things.append({'id': i, 'kind': 'bitmap', 'pieces': pieces(a, a + w * h), 'address': '0x%04X' % a, 'width_bytes': w, 'height': h,
                       'inside': True, 'used_by': by})
    with open(os.path.join(HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(json.dumps(t) for t in things) + '\n]\n')
    print(len(things), 'items')


if __name__ == '__main__':
    main()
