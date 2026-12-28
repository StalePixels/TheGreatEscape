"""Checks map.json against the tape, and draws what is in it to build/map/.

    python3 tools/map/check.py

It stops at an item outside the file, at two items in one place, at a pointer of a table that
leads to no item or into the middle of one, and at an object, a mask, a text or a voice of the tune that does not end
inside its item. Then it lists the bytes of the file that are in no item.
"""
import json
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import memory  # noqa: E402
import shapes  # noqa: E402

OUT = os.path.join(HERE, '..', '..', 'build', 'map')
M, word = shapes.M, shapes.word


def fail(text):
    sys.exit('map: ' + text)


def main():
    data = memory.tape()
    things = json.load(open(os.path.join(HERE, 'map.json')))
    owner, inside, starts, kinds = [None] * len(data), [None] * len(data), {}, {}
    for t in things:
        kinds[t['kind']] = kinds.get(t['kind'], 0) + 1
        for p in t['pieces']:
            o, n = p['offset'], p['length']
            if o < 0 or n <= 0 or o + n > len(data):
                fail('%s is outside the file' % t['id'])
            to = inside if t.get('inside') else owner
            for i in range(o, o + n):
                if to[i] and not t.get('inside'):
                    fail('%s and %s are at the same place, %d' % (to[i], t['id'], i))
                to[i] = t['id']
        if 'address' in t:
            starts[int(t['address'], 16)] = t['id']

    def item(a):
        return owner[memory.offset(a)]

    def lead(what, a):
        """a pointer leads to the start of an item"""
        if a not in starts:
            fail('%s leads to 0x%04X, where no item starts' % (what, a))

    def ends(what, a, b):
        if item(a) != item(b):
            fail('%s from 0x%04X does not end in its item' % (what, a))
    for n in range(1, 53):
        a = word(0x6BAD + 2 * (n - 1))
        if n in (6, 26, 27):
            continue
        lead('room %d' % n, a)
        r = shapes.room(n)
        ends('room %d' % n, a, r['end'] - 1)
        for o, x, y in r['objects']:
            if o >= shapes.OBJECTS or x > 23 or y > 15:
                fail('room %d has object %d at %d, %d' % (n, o, x, y))
        if any(k > 46 for k in r['masks']):
            fail('room %d has a mask that is not there' % n)
    for n in range(shapes.OBJECTS):
        lead('object %d' % n, word(0x7095 + 2 * n))
        if n not in shapes.objects_ok():
            fail('object %d does not end at the next one' % n)
    for n in range(20):
        a = word(0x7DCD + 2 * n)
        b = a
        while M[b] != 0xFF:
            if M[b] > 36:
                fail('text %d has letter %d' % (n, M[b]))
            b += 1
        ends('text %d' % n, a, b)
    for n in range(1, 46):
        a = b = word(0x7738 + 2 * n)
        while M[b] != 0xFF:
            if (M[b] & 127) >= 40 + 78:
                fail('route %d has %d' % (n, M[b]))
            b += 1
        ends('route %d' % n, a, b)
    for a in (0xF546, 0xF7C7):
        b = a
        while M[b] != 0xFF:
            if M[b] > 42:
                fail('the tune has note %d' % M[b])
            b += 1
        ends('a voice', a, b)
    for i in range(58 + 47):
        a = 0xEC01 + 8 * i if i < 58 else 0xEA7C + 7 * (i - 58)
        if M[a] > 29:
            fail('place %d has mask %d' % (i, M[a]))
    for row in shapes.camp():
        if max(row) > 217:
            fail('the camp has large tile %d' % max(row))
    for k in sorted(kinds):
        print('%-10s %d' % (k, kinds[k]))
    a = 0
    while a < len(data):
        b = a
        while b < len(data) and not owner[b]:
            b += 1
        if b > a:
            print('in no item: %d to %d' % (a, b - 1))
        a = b + 1
    draw()


def draw():
    os.makedirs(OUT, exist_ok=True)

    def picture(rows):
        im = Image.new('L', (len(rows[0]), len(rows)))
        im.putdata([255 * v for r in rows for v in r])
        return im
    tiles = [picture(shapes.large(n)) for n in range(218)]
    im = Image.new('L', (shapes.CAMP_W * 32, shapes.CAMP_H * 32))
    for y, r in enumerate(shapes.camp()):
        for x, n in enumerate(r):
            im.paste(tiles[n], (32 * x, 32 * y))
    im.save(os.path.join(OUT, 'camp.png'))
    im = Image.new('L', (8 * 200, 7 * 136), 90)
    for n in range(1, 53):
        if n in (6, 26, 27):
            continue
        for y, r in enumerate(shapes.room_tiles(n)):
            for x, t in enumerate(r):
                im.paste(picture(shapes.tile_rows(t)), ((n - 1) % 8 * 200 + 8 * x, (n - 1) // 8 * 136 + 8 * y))
    im.save(os.path.join(OUT, 'rooms.png'))
    im = Image.new('L', (19 * 30, 6 * 34), 90)
    for n in range(38):
        for k in (0, 1):
            im.paste(picture(shapes.shape(n)[k]), (n % 19 * 30, (n // 19 * 2 + k) * 34))
    for n in range(16):
        for k in (0, 1):
            im.paste(picture(shapes.thing(n)[k]), (n * 30, (4 + k) * 34))
    im.save(os.path.join(OUT, 'people.png'))


if __name__ == '__main__':
    main()
