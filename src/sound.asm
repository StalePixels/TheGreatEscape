; The interrupt of a video line, which ends a sound: channel A of the first AY goes silent.

SECTION code_user

PUBLIC _sound_end

_sound_end:
    push af
    push bc
    ld bc, 0xFFFD
    ld a, 8
    out (c), a
    ld b, 0xBF
    xor a
    out (c), a
    nextreg 0x22, 0
    nextreg 0xC4, 1
    pop bc
    pop af
    ei
    reti
