"""Looks for bytes of the original in the NEX and in every file that git would take.

    python3 test/leaks.py NEX

A run of 12 bytes of the tape that is not filler (at least 7 different bytes) must be nowhere.
The art in the NEX is packed, so it is also unpacked first from build/art, when it is there.
"""
import os
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
N = 12


def main():
    with open(os.path.join(ROOT, 'original', 'The Great Escape.tap'), 'rb') as f:
        tape = f.read()
    runs = {tape[i:i + N]: i for i in range(len(tape) - N) if len(set(tape[i:i + N])) > 6}
    names = subprocess.run(['git', 'ls-files', '--cached', '--others', '--exclude-standard'], cwd=ROOT, capture_output=True, text=True,
                           check=True).stdout.split('\n')
    files = [sys.argv[1]] + [os.path.join(ROOT, n) for n in names if n and os.path.isfile(os.path.join(ROOT, n))]
    art = os.path.join(ROOT, 'build', 'art')
    if os.path.isdir(art):
        files += [os.path.join(art, n) for n in os.listdir(art) if len(n) == 16]
    bad = 0
    for name in files:
        with open(name, 'rb') as f:
            data = f.read()
        hits = [(i, runs[data[i:i + N]]) for i in range(len(data) - N) if data[i:i + N] in runs]
        if hits:
            bad = 1
            print('%s: %d places, the first at %d is %d of the tape' % (os.path.relpath(name, ROOT), len(hits), *hits[0]))
    print('%d files, %s' % (len(files), 'BAD' if bad else 'nothing of the original'))
    return bad


if __name__ == '__main__':
    sys.exit(main())
