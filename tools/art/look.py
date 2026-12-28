"""The colours of the game. A colour is r, g, b from 0 to 7.

The world (camp and rooms) has one palette of ramps, dark to light, on Layer 2. At night, in
a room at night and in a tunnel the same indexes get other colours.
"""
RAMPS = {
    # name: colours from dark to light
    'stone': [(0, 0, 0), (0, 0, 1), (1, 1, 1), (2, 2, 2), (3, 3, 3), (4, 4, 3), (5, 5, 4), (6, 6, 5), (7, 7, 6)],
    'moss': [(1, 2, 1), (2, 3, 1)],
    'court': [(3, 2, 1), (4, 3, 2), (4, 4, 3), (5, 4, 3), (6, 5, 4)],
    'yard': [(2, 2, 0), (3, 2, 1), (4, 3, 1), (5, 4, 2)],
    'grass': [(0, 1, 0), (0, 2, 0), (1, 3, 0), (2, 4, 1), (3, 5, 1)],
    'roof': [(1, 0, 0), (2, 0, 0), (3, 1, 0), (4, 1, 1), (5, 2, 1), (6, 3, 2)],
    'plank': [(2, 1, 0), (3, 2, 1), (4, 3, 1), (5, 4, 2), (6, 5, 3)],
    'trim': [(3, 3, 2), (5, 5, 4), (7, 7, 5)],
    'glass': [(0, 1, 2), (1, 2, 4), (2, 4, 6), (5, 6, 7)],
    'steel': [(1, 1, 2), (2, 2, 3), (3, 4, 4), (5, 5, 6), (6, 7, 7)],
    'timber': [(1, 1, 0), (2, 1, 0), (3, 2, 0), (4, 3, 1), (6, 4, 2), (7, 6, 3)],
    'slate': [(0, 0, 1), (0, 1, 1), (1, 1, 2), (1, 2, 3)],
    'door': [(0, 1, 0), (1, 2, 1), (1, 3, 2), (2, 4, 3)],
    # rooms
    'floor': [(1, 0, 0), (2, 1, 0), (3, 2, 1), (4, 2, 1), (4, 3, 2)],
    'plaster': [(2, 2, 1), (3, 3, 2), (4, 4, 3), (5, 5, 3), (6, 6, 5)],
    'flag': [(1, 1, 1), (2, 2, 2), (3, 2, 2), (3, 3, 3)],         # stone floor
    'linen': [(3, 3, 4), (5, 5, 5), (7, 7, 7)],
    'blanket': [(1, 1, 0), (2, 2, 1), (3, 3, 1), (4, 4, 2)],
    'iron': [(0, 0, 0), (1, 1, 1), (2, 2, 3), (4, 4, 5)],
    'locker': [(0, 1, 1), (1, 2, 2), (2, 3, 3), (3, 4, 4), (5, 6, 5)],
    'red': [(2, 0, 0), (4, 0, 0), (6, 1, 1)],
    'skin': [(4, 2, 1), (6, 4, 2), (7, 5, 4)],
    'cloth': [(1, 1, 2), (2, 2, 3), (3, 3, 4), (4, 4, 5)],
    'earth': [(1, 0, 0), (2, 1, 0), (3, 1, 0), (4, 2, 1), (5, 3, 1), (6, 4, 2)],
}
CLEAR = 227
FIRST = {}
WORLD = [(0, 0, 0)]
for _n, _r in RAMPS.items():
    FIRST[_n] = len(WORLD)
    WORLD += _r
assert len(WORLD) <= 200


def ink(name, step):
    """The index of a shade. A step outside the ramp is its end."""
    n = len(RAMPS[name])
    return FIRST[name] + max(0, min(n - 1, step))


def night(c, r=.30, g=.36, b=.62, add=(0, 0, .55)):
    y = .3 * c[0] + .5 * c[1] + .2 * c[2]
    v = [k * (.4 * c[i] + .6 * y) + add[i] for i, k in enumerate((r, g, b))]
    return tuple(max(0, min(7, int(x + .5))) for x in v)


def moods():
    """The four palettes of the world: day, night, a room at night, a tunnel."""
    room = [night(c, .5, .62, .8, (0, 0, .4)) for c in WORLD]
    tunnel = [tuple(max(0, min(7, int(x + .5))) for x in (c[0] * 1.02, c[1] * .82, c[2] * .6)) for c in WORLD]
    return [WORLD, [(0, 0, 0)] + [night(c) for c in WORLD[1:]], [(0, 0, 0)] + room[1:], tunnel]


def rgb(c):
    return tuple(v * 255 // 7 for v in c)


def png_palette(colours):
    p = []
    for c in colours:
        p += rgb(c)
    p += [0] * (768 - len(p))
    p[3 * CLEAR:3 * CLEAR + 3] = [255, 0, 255]
    return p


# --- people and things: 16 colours each, on sprites and in the panel. 3 is no colour ---------
NOTHING = 3
_BODY = {0: (0, 0, 0), 1: (1, 1, 1), 2: (4, 2, 1), 4: (6, 4, 3), 5: (7, 6, 4), 14: (7, 7, 7)}
GROUPS = {
    'prisoner': {**_BODY, 6: (3, 1, 0), 7: (1, 1, 3), 8: (2, 3, 5), 9: (4, 5, 7), 10: (2, 1, 1), 11: (4, 3, 2), 12: (5, 4, 3),
                 13: (2, 1, 0), 15: (5, 2, 1)},
    'guard': {**_BODY, 6: (3, 4, 2), 7: (1, 2, 1), 8: (3, 4, 2), 9: (5, 6, 3), 10: (1, 1, 1), 11: (2, 3, 2), 12: (4, 4, 3),
              13: (1, 1, 1), 15: (6, 1, 0)},
    'chief': {**_BODY, 6: (2, 2, 3), 7: (1, 1, 2), 8: (3, 3, 4), 9: (5, 5, 6), 10: (1, 1, 2), 11: (2, 2, 3), 12: (4, 4, 5),
              13: (0, 0, 1), 15: (7, 1, 0)},
    'dog': {0: (0, 0, 0), 1: (1, 0, 0), 2: (2, 1, 0), 4: (4, 2, 0), 5: (6, 4, 1), 6: (7, 5, 3), 7: (7, 7, 7), 8: (3, 1, 0)},
    'movable': {0: (0, 0, 0), 1: (1, 1, 1), 2: (2, 2, 3), 4: (3, 4, 5), 5: (6, 6, 7), 6: (7, 3, 0), 7: (7, 6, 1), 8: (2, 1, 0),
                9: (4, 2, 0), 10: (5, 4, 1), 11: (7, 5, 2)},
    'thing': {0: (0, 0, 0), 1: (2, 2, 2), 2: (4, 4, 4), 4: (5, 6, 6), 5: (7, 7, 7), 6: (3, 1, 0), 7: (5, 3, 1), 8: (7, 5, 2),
              9: (7, 6, 0), 10: (7, 1, 0), 11: (1, 5, 1), 12: (3, 7, 3), 13: (7, 7, 4), 14: (2, 3, 6), 15: (4, 3, 0)},
}


def group(name):
    return [GROUPS[name].get(i, (7, 0, 7) if i == NOTHING else (0, 0, 0)) for i in range(16)]


# --- the panel: tiles of 16 colours. 0 to 2 are the wall behind it ----------------------------
_BACK = {0: (0, 0, 0), 1: (0, 0, 1), 2: (1, 1, 1)}
PANEL = {
    'wire': {**_BACK, 4: (2, 2, 3), 5: (4, 4, 5), 6: (6, 6, 7), 7: (4, 2, 0), 8: (6, 4, 0), 9: (7, 6, 1), 10: (7, 7, 5), 11: (1, 3, 1),
             12: (2, 5, 2), 13: (4, 7, 3)},
    'medal': {**_BACK, 4: (3, 0, 1), 5: (5, 0, 2), 6: (7, 1, 3), 7: (3, 3, 4), 8: (5, 5, 5), 9: (7, 7, 7), 10: (5, 3, 0), 11: (7, 5, 0),
              12: (7, 7, 3), 13: (1, 4, 6), 14: (3, 6, 7), 15: (1, 5, 2)},
    'pole': {**_BACK, 4: (3, 3, 4), 5: (5, 5, 6), 6: (7, 7, 7), 7: (0, 2, 0), 8: (1, 4, 0), 9: (3, 6, 1)},
}
# the letters: light at the top, dark at the foot. 4 to 6
TEXT = {'white': [(7, 7, 7), (6, 6, 6), (4, 4, 5)], 'yellow': [(7, 7, 3), (7, 6, 0), (6, 4, 0)], 'grey': [(4, 5, 5), (3, 4, 4), (2, 2, 3)]}
# the flag. 4 to 7
FLAG = {'green': [(1, 3, 0), (1, 5, 1), (3, 7, 2), (6, 7, 4)], 'red': [(3, 0, 0), (5, 0, 0), (7, 1, 0), (7, 4, 3)]}


def panel_palettes():
    """16 groups of 16 colours for the tilemap."""
    names = ['wire', 'medal', 'pole']
    out = [[PANEL[n].get(i, (0, 0, 0)) for i in range(16)] for n in names]
    out.append(group('thing'))
    for n in TEXT:
        out.append([(0, 0, 0), (0, 0, 1), (1, 1, 1), (0, 0, 0)] + TEXT[n] + [(0, 0, 0)] * 9)
    for n in FLAG:
        out.append([(0, 0, 0), (0, 0, 1), (1, 1, 1), (0, 0, 0)] + FLAG[n] + [(0, 0, 0)] * 8)
    return out + [[(0, 0, 0)] * 16] * (16 - len(out))
