; The loops of the view. view.h says what each is for.

SECTION BANK_17

PUBLIC _b_src, _b_dst, _b_rows, _b_shift, _b_flip, _b_width, _b_skip, _b_step, _b_cover
PUBLIC _cell_copy, _look_copy, _piece_copy, _cover_and, _tile_cover
EXTERN _look_high, _wide_high

_b_src:   defw 0
_b_dst:   defw 0
_b_width: defw 0
_b_skip:  defw 0
_b_step:  defw 0
_b_cover: defw 0
_b_rows:  defb 0
_b_shift: defb 0
_b_flip:  defb 0

; for (y = 8; y; --y, src += 24, dst += 248) for (x = 8; x; --x) *dst++ = *src++;
_cell_copy:
    ld hl, (_b_src)
    ld de, (_b_dst)
    ld a, 8
cell_row:
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ld bc, 24
    add hl, bc
    ld bc, 248
    ex de, hl
    add hl, bc
    ex de, hl
    dec a
    jr nz, cell_row
    ret

; for (; rows; --rows, src += 64, dst += 64) for (x = 192; x; --x) *dst++ = look[*src++];
; src and dst start on a page of 256.
_look_copy:
    ld hl, (_b_src)
    ld de, (_b_dst)
    ld a, (_look_high)
    ld b, a
look_row:
    ld l, 0
    ld e, l
look_pixel:
    ld c, (hl)
    ld a, (bc)
    ld (de), a
    inc l
    inc e
    ld c, (hl)
    ld a, (bc)
    ld (de), a
    inc l
    inc e
    ld a, e
    cp 192
    jr c, look_pixel
    inc h
    inc d
    ld a, (_b_rows)
    dec a
    ld (_b_rows), a
    jr nz, look_row
    ret

; do { for (n = width; n; --n, ++src, ++dst) if (*src != CLEAR) *dst = *src;
;      src += skip; dst += step; } while (--rows);
_piece_copy:
    ld hl, (_b_src)
    ld de, (_b_dst)
piece_row:
    ld bc, (_b_width)
    ld a, 227
    ldirx
    ld bc, (_b_skip)
    add hl, bc
    ld bc, (_b_step)
    ex de, hl
    add hl, bc
    ex de, hl
    ld a, (_b_rows)
    dec a
    ld (_b_rows), a
    jr nz, piece_row
    ret

; for (n = 8; n; --n) *dst++ &= *src++;
_cover_and:
    pop hl
    pop de
    ex (sp), hl
    ld b, 8
cover_byte:
    ld a, (de)
    and (hl)
    ld (de), a
    inc de
    inc hl
    djnz cover_byte
    ret

; For each of 16 rows: 16 bits of the cover, from bit b_shift of the column at b_cover on.
; The columns are 40 bytes apart. A 0 makes its pixel 3, which is no colour. With b_flip the
; hardware mirrors the sprite, so the bits are mirrored first. In C, for a byte of the cover:
;   for (n = 0; n < 4; ++n) *dst++ = (*src++ ^ 0x33) & wide[n][bits] ^ 0x33;
; wide has two pixels of 4 bits for two bits. It starts on a page of 256.
_tile_cover:
    ld hl, (_b_src)
    ld de, (_b_dst)
    exx
    ld hl, (_b_cover)
    exx
    ld a, 16
tile_row:
    ex af, af'
    exx
    push hl
    ld d, (hl)
    add hl, 40
    ld e, (hl)
    add hl, 40
    ld c, (hl)
    ld a, (_b_shift)
    or a
    jr z, tile_straight
    ld b, a
    push de
    ld d, 0
    ld e, c
    bsla de, b
    ld c, d
    pop de
    bsla de, b
    ld a, e
    or c
    ld e, a
tile_straight:
    ld a, (_b_flip)
    or a
    jr z, tile_bits
    ld a, e
    mirror a
    ld c, a
    ld a, d
    mirror a
    ld e, a
    ld d, c
tile_bits:
    ld a, d
    call tile_byte
    ld a, e
    call tile_byte
    pop hl
    inc hl
    exx
    ex af, af'
    dec a
    jp nz, tile_row
    ret

; 8 pixels, with the bits in A. The other registers are in: HL source, DE destination.
tile_byte:
    inc a
    jr z, tile_all
    dec a
    jr z, tile_nothing
    ld l, a
    ld a, (_wide_high)
    ld h, a
    ld b, 4
tile_pair:
    ld a, (hl)
    inc h
    exx
    ld c, a
    ld a, (hl)
    xor 0x33
    and c
    xor 0x33
    ld (de), a
    inc hl
    inc de
    exx
    djnz tile_pair
    ret
tile_all:
    exx
    ldi
    ldi
    ldi
    ldi
    exx
    ret
tile_nothing:
    exx
    ld a, 0x33
    ld (de), a
    inc de
    ld (de), a
    inc de
    ld (de), a
    inc de
    ld (de), a
    inc de
    add hl, 4
    exx
    ret
