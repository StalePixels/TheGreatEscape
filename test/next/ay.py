"""Judges the AY lines of a log from stage.lua: python3 test/next/ay.py LOG MEMORY

The tune: each note of the two voices against the original's table. The sounds: pitch and
length against the original's loop, 16 * wait + 33 T-states for each half of a wave.
"""
import sys

M = open(sys.argv[2], 'rb').read()
SOUNDS = {'take': (48, 48), 'drop': (48, 64), 'bell': (37, 48), 'door': (32, 48), 'comes': (32, 64)}


def main():
    rows = [tuple(map(int, x.split('ay ')[1].split())) for x in open(sys.argv[1]) if 'stage ay ' in x]
    notes, reg, got, start, bad = ([], []), {}, [], None, 0
    for t, r, v in rows:
        reg[r] = v
        if r in (8, 9) and v in (14, 12) and (r, v) != (8, 12):
            i = r - 8
            notes[i].append((t, reg.get(2 * i, 0) | reg.get(2 * i + 1, 0) << 8))
        if r == 8 and v == 12:
            start = t
        if r == 8 and v == 0 and start:
            got.append((start, t - start, reg[0]))
            start = None
    for i, at in enumerate((0xF546, 0xF7C7)):
        want = []
        k = 1
        while M[at + k] != 0xFF:
            n = M[at + k]
            if n:
                want.append(3 * ((M[0xFA48 + 2 * n] | M[0xFA49 + 2 * n] << 8) + 1))
            k += 1
        mine = [p for _, p in notes[i]]
        ok = mine == want[:len(mine)]
        bad |= not ok
        print('voice %d: %d notes, %s' % (i, len(mine), 'as the original' if ok else 'DIFFERENT %s %s' % (mine[:8], want[:8])))
    if len(notes[0]) > 4:
        print('a step: %.0f T-states' % ((notes[0][3][0] - notes[0][0][0]) / 6))
    for t, n, period in got:
        name = min(SOUNDS, key=lambda s: abs(SOUNDS[s][0] * (16 * SOUNDS[s][1] + 33) - n) + 1000 * abs((16 * SOUNDS[s][1] + 33) / 16 - period))
        c, w = SOUNDS[name]
        want = c * (16 * w + 33)
        ok = abs(n - want) < 1500 and abs(period - (16 * w + 33) / 16) < 1
        bad |= not ok
        print('%-5s at %d: %d T-states for %d, period %d for %.1f%s' % (name, t, n, want, period, (16 * w + 33) / 16, '' if ok else ' DIFFERENT'))
    return bad


if __name__ == '__main__':
    sys.exit(main())
