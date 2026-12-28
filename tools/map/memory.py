"""The memory of the running game, from the tape.

The tape is plain. The loader puts four blocks at 0x5E00 to 0xFF81, then moves 40928
bytes from 0x5E00 down to 0x5B00 and jumps to 0xF163. memory() gives 65536 bytes, and
offset() the place of an address in the file.
"""
import os
import sys

TAPE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'original', 'The Great Escape.tap')

# (address when the game runs, offset in the file, length). A later block goes over the end of the one before it.
PARTS = [
    (0x5B00, 13615, 30000),
    (0xD030, 43619, 5940),
    (0xE764, 8987 + 4, 4604),       # its first 4 bytes and last 2 are under the blocks beside it
    (0xF960, 49563, 384),
    (0xFDE0, 49563 + 384, 418),     # not moved: the start, and the readers of the keys and joysticks
]
FIRST, LAST = 0x5B00, 0xFADF
START = 0xF163


def tape():
    with open(TAPE, 'rb') as f:
        return f.read()


def memory(data=None):
    data = data or tape()
    m = bytearray(65536)
    m[0x4000:0x5B00] = data[2071:2071 + 6912]
    for at, offset, n in PARTS:
        m[at:at + n] = data[offset:offset + n]
    return bytes(m)


def offset(address):
    for at, start, n in PARTS:
        if at <= address < at + n:
            return start + address - at
    raise ValueError('0x%04X is not on the tape' % address)


if __name__ == '__main__':
    with open(sys.argv[1], 'wb') as f:
        f.write(memory())
