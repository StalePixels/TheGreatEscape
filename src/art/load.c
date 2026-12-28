/* The start: the original's bytes, the art over them, the masks and the tables. After this
 * nothing reads the card. */
#include <string.h>
#include <arch/zxn.h>
#include <compress/zx0.h>

#include "file/file.h"
#include "mem/mem.h"
#include "../spooge.h"
#include "../mask.h"
#include "art.h"

#define PACKED ((u8 *)0x4000)           /* a packed page, at most 6K */

static const u8 outlines[5] = OUTLINES;
static const u8 outline_at[5][2] = OUTLINE_AT;

/* A pointer to 8K or more of the original from address a on, in MMU0 and MMU1. */
static const u8 *orig(u16 a)
{
    u8 page = PAGE_FILE + (u8)((a - 0x5B00) >> 13);

    ZXN_NEXTREGA(REG_MMU0, page);
    ZXN_NEXTREGA(REG_MMU1, page + 1);
    return (const u8 *)((a - 0x5B00) & 0x1FFF);
}

static u16 word_at(u16 a)
{
    const u8 *p = orig(a);

    return p[0] | p[1] << 8;
}

static u8 byte_at(u16 a)
{
    return *orig(a);
}

/* n rows of white pixels of the original at a, on a picture of one byte for a pixel. */
static void over(u16 a, u8 *dst, u8 rows, u16 step)
{
    xo.src = orig(a);
    xo.dst = dst;
    xo.rows = rows;
    xo.step = step;
    xor_bytes();
}

static void over4(const u8 *src, u8 *dst, u8 rows, u8 value, u16 step)
{
    xo.src = src;
    xo.dst = dst;
    xo.rows = rows;
    xo.value = value;
    xo.step = step;
    xor_nibbles();
}

/* --- the pages -------------------------------------------------------------------------------- */

static u8 pages_read(void)
{
    static u16 sizes[ART_PAGES];
    u8 i;

    if (sp_nex_data_seek(0UL - ART_SIZE) || sp_nex_data_read(PACKED, sizeof sizes) != sizeof sizes)
        return SPO_PROGRAM;
    memcpy(sizes, PACKED, sizeof sizes);
    for (i = 0; i < ART_PAGES; ++i) {
        if (sp_nex_data_read(PACKED, sizes[i]) != sizes[i])
            return SPO_PROGRAM;
        ZXN_NEXTREGA(REG_MMU3, 96 + i);
        dzx0_standard(PACKED, WIN3);
        ZXN_NEXTREG(REG_MMU3, 11);
    }
    return SPO_OK;
}

/* --- the camp ------------------------------------------------------------------------------------ */

/* Which painted tile each cell of the camp has: the first one of the original's tile, and its look. */
static u16 first[220];

static void camp_make(void)
{
    static u8 looks[220];
    u16 i, v, a;
    u8 n, k, s, *dst;
    const u8 *rank = WIN3 + TABLE_RANK;
    u16 *places = (u16 *)WIN2;

    memset(looks, 0, sizeof looks);
    ZXN_NEXTREG(REG_MMU3, PAGE_TABLES);
    for (i = 0; i < 54 * 34; ++i) {
        n = byte_at(0xBCEE + i);
        if (looks[n] <= rank[i])
            looks[n] = rank[i] + 1;
    }
    for (n = 0, v = 0; n < 220; ++n) {
        first[n] = v;
        v += looks[n];
    }
    ZXN_NEXTREG(REG_MMU2, PAGE_CELLS);
    for (i = 0; i < 54 * 34; ++i)
        places[i] = first[byte_at(0xBCEE + i)] + rank[i];
    for (n = 0; n < 218; ++n)
        for (k = 0; k < looks[n]; ++k) {
            v = first[n] + k;
            ZXN_NEXTREGA(REG_MMU3, PAGE_CAMP + (u8)(v >> 3));
            dst = WIN3 + ((v & 7) << 10);
            for (s = 0; s < 16; ++s) {
                a = byte_at(0x5B00 + 16 * n + s);
                a = (n < 45 ? 0x8590 : n >= 139 && n < 204 ? 0x90F8 : 0x8A18) + (a << 3);
                over(a, dst + ((u16)(s >> 2) << 8) + ((s & 3) << 3), 8, 24);
            }
        }
}

/* --- the rooms -------------------------------------------------------------------------------------- */

/* The white pixels of an object, with its left upper tile at dst, `across` pixels to a row. */
static void object_over(u8 n, u8 page, u16 at, u16 across)
{
    u16 a = word_at(0x7095 + 2 * n);
    u8 w = byte_at(a), h = byte_at(a + 1), x = 0, y = 0, c, t, up;
    u16 to;

    a += 2;
    while (y < h) {
        t = byte_at(a++);
        c = 1;
        up = 0;
        if (t == 0xFF) {
            c = byte_at(a++);
            if (c != 0xFF) {
                t = byte_at(a++);
                up = c < 0x80;
                c &= up ? 15 : 0x7F;
            } else {
                c = 1;
            }
        }
        for (; c && y < h; --c, t += up) {
            if (t) {
                to = at + y * (across << 3) + (x << 3);
                ZXN_NEXTREGA(REG_MMU3, page + (u8)(to >> 13));
                over(0x9768 + ((u16)t << 3), WIN3 + (to & 0x1FFF), 8, across - 8);
            }
            if (++x == w) {
                x = 0;
                ++y;
            }
        }
    }
}

static void rooms_make(void)
{
    u8 i, n, w, h;
    u16 at = 0, size;
    u8 page = PAGE_PIECES;
    piece_t *p = pieces;

    for (i = 0; i < 5; ++i)
        object_over(outlines[i], PAGE_BASES + 4 * i, ((u16)outline_at[i][1] << 11) + (outline_at[i][0] << 3), 256);
    for (n = 0; n < 54; ++n, ++p) {
        p->page = 0;
        if (memchr(outlines, n, 5) || n == 21)
            continue;
        w = byte_at(word_at(0x7095 + 2 * n));
        h = byte_at(word_at(0x7095 + 2 * n) + 1);
        size = (u16)(w * h) << 6;
        if (at + size > 0x2000) {
            at = 0;
            ++page;
        }
        p->page = page;
        p->at = at;
        p->w = w << 3;
        p->h = h << 3;
        object_over(n, page, at, (u16)w << 3);
        at += size;
    }
}

/* --- people, things, the panel ----------------------------------------------------------------------- */

/* A picture with a mask, as `across` x `down` sprites of 16 x 16. */
static void figure_over(u16 def, u8 *dst, u8 across, u8 down)
{
    static u8 row[8];
    u8 w = byte_at(def) - 1, h = byte_at(def + 1), x, y, half;
    u16 pic = word_at(def + 2), mask = word_at(def + 4);
    u8 *to;

    if (across == 1)
        w = 2;                          /* the original's things have their width without the 1 */
    for (y = 0; y < h && y < (u8)(down << 4); ++y)
        for (x = 0; x < w; ++x) {
            half = x & 1;
            to = dst + ((u16)((y >> 4) * across + (x >> 1)) << 7) + ((y & 15) << 3) + (half << 2);
            row[0] = byte_at(pic + y * w + x);
            over4(row, to, 1, 0xFF, 0);
            row[0] = byte_at(mask + y * w + x) & ~row[0];
            over4(row, to, 1, 0x33, 0);
        }
}

static void people_make(void)
{
    u8 n;

    for (n = 0; n < 38; ++n) {
        ZXN_NEXTREGA(REG_MMU3, PAGE_FIGURES + (n >> 4));
        figure_over(0xCE22 + 6 * n, WIN3 + ((u16)(n & 15) << 9), 2, 2);
    }
    ZXN_NEXTREG(REG_MMU3, PAGE_SMALL);
    for (n = 0; n < 16; ++n)
        figure_over(0xDD7D + 6 * n, WIN3 + SMALL_THINGS + ((u16)n << 7), 1, 1);
}

static void panel_make(void)
{
    static u8 done[PANEL_TILES];
    static u8 cells[2 * PANEL_CELLS];
    const u8 *c = cells;
    u16 a = 0xF076, at;
    u8 i, k, n, t;
    u8 *map;

    memset(done, 0, sizeof done);
    ZXN_NEXTREG(REG_MMU3, PAGE_TABLES);
    memcpy(cells, WIN3 + TABLE_CELLS, sizeof cells);
    /* the wall everywhere, and a hole for the window */
    ZXN_NEXTREG(REG_MMU2, PAGE_TILES);
    map = WIN2;
    for (i = 0; i < 32; ++i)
        for (k = 0; k < 40; ++k) {
            n = i >= 6 && i < 22 && k >= 11 && k < 34;
            *map++ = n ? TILE_NONE : (i & 1) << 1 | (k & 1);
            *map++ = IN_WIRE;
        }
    for (i = 18; i; --i) {
        at = word_at(a);
        n = byte_at(a + 2);
        /* the original's screen address as a cell */
        map = WIN2 + 2 * (40 * (4 + (u8)((at >> 8 & 0x18) + (at >> 5 & 7))) + 4 + (u8)(at & 31));
        a += 3;
        for (k = n & 0x7F; k; --k, ++a, c += 2) {
            if (c[0] != 0xFF) {
                map[0] = c[0];
                map[1] = c[1];
            }
            map += n & 0x80 ? 80 : 2;
            t = byte_at(a);
            if (c[0] != 0xFF && !done[c[0]]) {
                done[c[0]] = 1;
                ZXN_NEXTREG(REG_MMU3, PAGE_SMALL);
                over4(orig(0x7F00 + 9 * t), WIN3 + SMALL_TILES + ((u16)c[0] << 5), 8, 0xFF, 0);
            }
        }
    }
    ZXN_NEXTREG(REG_MMU3, PAGE_SMALL);
    for (i = 0; i < 37; ++i)
        over4(orig(0xA69E + 8 * i), WIN3 + SMALL_LETTERS + ((u16)i << 5), 8, 0xFF, 0);
    for (k = 0; k < 2; ++k)
        for (i = 0; i < 25; ++i)
            for (n = 0; n < 3; ++n)
                over4(orig((k ? 0xDA29 : 0xDA6B) + 3 * i + n), WIN3 + SMALL_FLAGS + 300 * k + 12 * i + 4 * n, 1, 0xFF, 0);
    for (k = 0; k < 2; ++k)
        over4(orig(k ? 0xA153 : 0xA147), WIN3 + SMALL_CLAPPERS + 48 * k, 12, 0xFF, 0);
    memcpy(WIN2 + (TILE_DEFS - TILE_MAP), WIN3 + SMALL_TILES, (u16)PANEL_TILES << 5);
    memcpy(WIN2 + (TILE_DEFS - TILE_MAP) + ((u16)TILE_LETTER << 5), WIN3 + SMALL_LETTERS, 37 << 5);
    memset(WIN2 + (TILE_DEFS - TILE_MAP) + ((u16)TILE_FLAG << 5), 0x33, (15 + 8 + 1) << 5);
}

/* --- masks and tables ------------------------------------------------------------------------------------ */

/* How many tiles of each mask a list uses. Some lists go past the end of a mask, as in the original. */
static u16 mask_size[30];

static void masks_count(u16 a, u8 n, u8 step)
{
    u8 k, w;
    u16 size;

    for (; n; --n, a += step) {
        k = byte_at(a);
        w = byte_at(word_at(0xEBC5 + 2 * k));
        size = (byte_at(a + 4) - byte_at(a + 3)) * w + byte_at(a + 2) - byte_at(a + 1) + 1;
        if (size > mask_size[k])
            mask_size[k] = size;
    }
}

static void masks_make(void)
{
    masks_t *m = (masks_t *)WIN3;
    u8 i, c, t;
    u16 a, n;
    u8 *to = m->tiles;

    ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
    memset(mask_size, 0, sizeof mask_size);
    masks_count(0xEC01, 58, 8);
    masks_count(0xEA7C, 47, 7);
    memcpy(m->camp, orig(0xEC01), sizeof m->camp);
    memcpy(m->room, orig(0xEA7C), sizeof m->room);
    memcpy(m->shapes, orig(0x8218), sizeof m->shapes);
    for (i = 0; i < 30; ++i) {
        a = word_at(0xEBC5 + 2 * i);
        m->width[i] = byte_at(a++);
        m->from[i] = to - WIN3;
        for (n = mask_size[i]; n; ) {
            t = byte_at(a++);
            c = 1;
            if (t & 0x80) {
                c = t & 0x7F;
                t = byte_at(a++);
            }
            for (; c && n; --c, --n)
                *to++ = t;
        }
    }
}

static void tables_make(void)
{
    const part_t *p = tab_parts;
    u8 *to = (u8 *)&tab;

    for (; p->size; ++p) {
        memcpy(to, orig(p->from), p->size);
        to += p->size;
    }
}

/* --- the start -------------------------------------------------------------------------------------------- */

void art_load(void)
{
    static u8 r;

    arg[0] = file_read();
    if (arg[0] != SPO_OK)
        return;
    r = pages_read();
    arg[0] = r;
    if (r != SPO_OK)
        return;
    camp_make();
    rooms_make();
    people_make();
    panel_make();
    masks_make();
    tables_make();
    ZXN_NEXTREG(REG_MMU2, 10);
    ZXN_NEXTREG(REG_MMU3, 11);
    block_in();
}
