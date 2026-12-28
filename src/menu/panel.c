/* The panel around the window: the flag, the bell, the score, the things and the text line. */
#include <string.h>
#include <arch/zxn.h>

#include "menu.h"

#define DEFS ((u8 *)TILE_DEFS)
#define IN_POISON 0x90
#define TEXT_LONG 19            /* the longest text. The medals are after it */

static u8 flag_at, flag_kind, flag_colour, held_shown[2], food_shown, bell_shown, score_shown[5], line_shown[TEXT_LONG];

const u8 *orig(u16 a)
{
    u8 page = PAGE_FILE + (u8)((a - 0x5B00) >> 13);

    ZXN_NEXTREGA(REG_MMU2, page);
    ZXN_NEXTREGA(REG_MMU3, page + 1);
    return WIN2 + ((a - 0x5B00) & 0x1FFF);
}

u8 *cell(u8 x, u8 y)
{
    ZXN_NEXTREG(REG_MMU3, PAGE_TILES);
    return (u8 *)TILE_MAP + 2 * (40 * (y + 4) + x + 4);
}

/* The tile of a letter. 0x23 is the space. */
static u8 tile_of(u8 letter)
{
    if (letter == 0x23)
        return TILE_NONE;
    return letter + TILE_LETTER;
}

void letters(const u8 *from, u16 at, u8 n, u8 colour)
{
    static u8 word[32];
    u8 *to, i;

    memcpy(word, from, n);
    to = cell(at & 31, (at >> 8 & 0x18) + (at >> 5 & 7));
    for (i = 0; i < n; ++i) {
        *to++ = tile_of(word[i]);
        *to++ = colour;
    }
}

const u8 *text_at(const u8 *p, u8 colour)
{
    letters(p + 3, p[0] | p[1] << 8, p[2], colour);
    return p + 3 + p[2];
}

void window_clear(void)
{
    u8 x, y, *to;

    for (y = 2; y < 18; ++y) {
        to = cell(7, y);
        for (x = 23; x; --x) {
            *to++ = TILE_NONE;
            *to++ = IN_WIRE;
        }
    }
}

/* The wall in n tiles from tile `to` on, for cells that start at an even or odd column and row. */
static void wall(u8 to, u8 across, u8 down, u8 odd_x, u8 odd_y)
{
    const u8 *back = WIN2 + SMALL_TILES;
    u8 x, y;

    ZXN_NEXTREG(REG_MMU2, PAGE_SMALL);
    ZXN_NEXTREG(REG_MMU3, PAGE_TILES);
    for (y = 0; y < down; ++y)
        for (x = 0; x < across; ++x, ++to)
            memcpy(DEFS + ((u16)to << 5), back + ((u16)(((y + odd_y) & 1) << 1 | ((x + odd_x) & 1)) << 5), 32);
}

/* A picture of 4-bit pixels over tiles. 3 is no colour. */
static void over(const u8 *from, u8 width, u8 rows, u8 to, u8 across, u8 y)
{
    u8 x, v, *d;

    for (; rows; --rows, ++y)
        for (x = 0; x < width; ++x) {
            v = *from++;
            if (v == 0x33)
                continue;
            d = DEFS + ((u16)(to + (y >> 3) * across + (x >> 2)) << 5) + ((y & 7) << 2) + (x & 3);
            if ((v & 0xF0) == 0x30)
                v = (v & 15) | (*d & 0xF0);
            else if ((v & 15) == 3)
                v = (v & 0xF0) | (*d & 15);
            *d = v;
        }
}

static void flag(void)
{
    u8 y = 128 - g.morale_shown, kind = g.tick >> 1 & 1, colour = g.red ? IN_RED : IN_GREEN, r, x, *c;

    if (y == flag_at && kind == flag_kind && colour == flag_colour)
        return;
    if (flag_at != NONE && flag_at >> 3 != y >> 3)
        for (r = 0; r < 5; ++r) {
            c = cell(2, (flag_at >> 3) + r);
            for (x = 0; x < 3; ++x) {
                *c++ = (r + (flag_at >> 3) & 1) << 1 | (x & 1);
                *c++ = IN_WIRE;
            }
        }
    flag_at = y;
    flag_kind = kind;
    flag_colour = colour;
    wall(TILE_FLAG, 3, 5, 0, y >> 3);
    over(WIN2 + SMALL_FLAGS + (kind ? 300 : 0), 12, 25, TILE_FLAG, 3, y & 7);
    for (r = 0; r < 5; ++r) {
        c = cell(2, (y >> 3) + r);
        for (x = 0; x < 3; ++x) {
            *c++ = TILE_FLAG + 3 * r + x;
            *c++ = colour;
        }
    }
}

static void held(u8 i)
{
    u8 n = g.held[i], r, *c, tile = TILE_HELD + 4 * i, x = i ? 10 : 7, colour = IN_WIRE;

    held_shown[i] = n;
    wall(tile, 2, 2, x, 0);
    if (n != NONE) {
        colour = IN_THING;
        memset(DEFS + ((u16)tile << 5), 0x33, 4 << 5);
        over(WIN2 + SMALL_THINGS + ((u16)n << 7), 8, 16, tile, 2, 0);
        if (n == FOOD && food_shown)
            colour = IN_POISON;
    }
    for (r = 0; r < 2; ++r) {
        c = cell(x, 20 + r);
        c[0] = tile + 2 * r;
        c[1] = colour;
        c[2] = tile + 2 * r + 1;
        c[3] = colour;
    }
}

static void bell(void)
{
    const u8 *p;
    u8 a, b, *c;

    bell_shown = g.bell_lit;
    c = cell(14, 20);
    a = c[0];
    b = c[80];
    ZXN_NEXTREG(REG_MMU2, PAGE_SMALL);
    p = WIN2 + SMALL_CLAPPERS + (bell_shown ? 48 : 0);
    memcpy(DEFS + ((u16)a << 5), p, 32);
    memcpy(DEFS + ((u16)b << 5), p + 32, 16);
}

/* After a pass, and at the menu for the flag. */
void panel_pass(void)
{
    u8 i, *c, food = *AT(FOOD_AT) & 0x20;

    flag();
    if (bell_shown != g.bell_lit)
        bell();
    if (food != food_shown) {
        food_shown = food;
        held_shown[0] = held_shown[1] = 0xFE;
    }
    for (i = 0; i < 2; ++i)
        if (held_shown[i] != g.held[i])
            held(i);
    for (i = 0; i < 5; ++i)
        if (score_shown[i] != g.score[i]) {
            score_shown[i] = g.score[i];
            c = cell(20 + 2 * i, 20);
            c[0] = TILE_LETTER + g.score[i];
            c[1] = IN_WHITE;
        }
    for (i = 0; i < TEXT_LONG; ++i)
        if (line_shown[i] != line[i]) {
            line_shown[i] = line[i];
            c = cell(i, 23);
            c[0] = tile_of(line[i]);
            c[1] = IN_YELLOW;
        }
}

/* Once: the band for the text line, and nothing is shown yet. */
void menu_start(void)
{
    u8 i, *c;

    c = (u8 *)TILE_MAP + 2 * 40 * 27;
    ZXN_NEXTREG(REG_MMU3, PAGE_TILES);
    for (i = 0; i < 4 + TEXT_LONG; ++i) {
        *c++ = TILE_NONE;
        *c++ = IN_WIRE;
    }
    flag_at = NONE;
    held_shown[0] = held_shown[1] = 0xFE;
    memset(score_shown, NONE, 5);
    memset(line_shown, 0x23, TEXT_LONG);
    bell_shown = NONE;
    g.held[0] = g.held[1] = NONE;
    panel_pass();
}
