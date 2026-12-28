; The two loops that bring the art and the original together. In C:
;   do {
;       for (b = *src++, n = 8; n; --n, b <<= 1, ++dst) if (b & 128) *dst ^= 0xFF;
;       dst += step;
;   } while (--rows);
; xor_nibbles does the same for two pixels in a byte, with `value`.

SECTION BANK_18

PUBLIC _xo, _xor_bytes, _xor_nibbles

_xo:
src:   defw 0
dst:   defw 0
rows:  defb 0
value: defb 0
step:  defw 0

_xor_bytes:
    ld hl, (src)
    ld de, (dst)
    ld a, (rows)
    ld b, a
bytes_row:
    push bc
    ld c, (hl)
    inc hl
    push hl
    ex de, hl
    ld b, 8
bytes_pixel:
    rl c
    jr nc, bytes_next
    ld a, (hl)
    cpl
    ld (hl), a
bytes_next:
    inc hl
    djnz bytes_pixel
    ld de, (step)
    add hl, de
    ex de, hl
    pop hl
    pop bc
    djnz bytes_row
    ret

_xor_nibbles:
    ld hl, (src)
    ld de, (dst)
    ld a, (rows)
    ld b, a
nibbles_row:
    push bc
    ld c, (hl)
    inc hl
    push hl
    ex de, hl
    ld b, 4
nibbles_pair:
    xor a
    rl c
    jr nc, nibbles_low
    or 0xF0
nibbles_low:
    rl c
    jr nc, nibbles_put
    or 0x0F
nibbles_put:
    ld de, (value)
    and e
    xor (hl)
    ld (hl), a
    inc hl
    djnz nibbles_pair
    ld de, (step)
    add hl, de
    ex de, hl
    pop hl
    pop bc
    djnz nibbles_row
    ret
