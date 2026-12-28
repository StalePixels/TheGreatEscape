/* The world on Layer 2. The camp scrolls: the picture of 256 x 192 is a window of the map that
 * wraps, and only new columns and rows are drawn. A room is drawn once. */
#include <string.h>
#include <arch/zxn.h>

#include "view.h"

#define SPARE 12                        /* bank of the second picture, pages 24 to 29 */

u16 cam_x, cam_y, from_x, from_y, to_x, to_y;
static u8 bank = 9, bank_next = 9;      /* shown, and shown from the next send on */
static u8 have, x0, x1, y0, y1;         /* cells of the camp that are drawn. x1 and y1 are the last */
static u8 look_room[511];               /* `look` is in it, on a page of 256 */
u8 look_high;

static void to_page(u8 page)
{
    ZXN_NEXTREGA(REG_MMU2, page);
}

/* The first four rows of the map have nothing: the camp starts below them. */
#define CAMP_TOP 4

/* Cells left to right of row y, or from the top of column x. */
static void cells(u8 x, u8 y, u8 n, u8 down)
{
    u16 v;
    u8 ly, my, r;

    for (; n; --n) {
        ly = y % 24;
        b_dst = WIN2 + ((u16)(ly & 3) << 11) + ((x & 31) << 3);
        my = y - CAMP_TOP;
        if (x < 216 && my < 136) {
            ZXN_NEXTREG(REG_MMU3, PAGE_CELLS);
            v = ((const u16 *)WIN3)[(u16)(my >> 2) * 54 + (x >> 2)];
            ZXN_NEXTREGA(REG_MMU3, PAGE_CAMP + (u8)(v >> 3));
            b_src = WIN3 + ((v & 7) << 10) + ((u16)(my & 3) << 8) + ((x & 3) << 3);
            to_page((bank << 1) + (ly >> 2));
            cell_copy();
        } else {
            to_page((bank << 1) + (ly >> 2));
            for (r = 8; r; --r, b_dst += 256)
                memset(b_dst, 0, 8);
        }
        if (down)
            ++y;
        else
            ++x;
    }
}

static void need(u8 a0, u8 a1, u8 b0, u8 b1)
{
    u8 i;

    if (!have || a0 > x1 || a1 < x0 || b0 > y1 || b1 < y0) {
        for (i = b0; i <= b1; ++i)
            cells(a0, i, a1 - a0 + 1, 0);
    } else {
        for (i = a0; i <= a1; ++i)
            if (i < x0 || i > x1)
                cells(i, b0, b1 - b0 + 1, 1);
        if (a0 < x0)
            x0 = a0;
        for (i = b0; i <= b1; ++i)
            if (i < y0 || i > y1)
                cells(a0, i, a1 - a0 + 1, 0);
    }
    have = 1;
    x0 = a0;
    x1 = a1;
    y0 = b0;
    y1 = b1;
}

void world_forget(void)
{
    have = 0;
}

/* All that the window can show between its two places. */
void world_follow(void)
{
    u16 left = from_x < to_x ? from_x : to_x, right = from_x < to_x ? to_x : from_x;
    u16 top = from_y < to_y ? from_y : to_y, low = from_y < to_y ? to_y : from_y;

    need(left >> 3, (right + VIEW_W - 1) >> 3, top >> 3, (low + VIEW_H - 1) >> 3);
}

/* The colours for the floor and the walls of this room. */
static void look_set(void)
{
    u8 i, n;
    const u8 *swap;
    u8 *look = (u8 *)(((u16)look_room + 255) & 0xFF00);

    look_high = (u16)look >> 8;
    i = 0;
    do
        look[i] = i;
    while (++i);
    ZXN_NEXTREG(REG_MMU3, PAGE_TABLES);
    n = g.room < 29 ? WIN3[TABLE_STYLE + g.room - 1] : 0;
    swap = WIN3 + TABLE_SWAPS + 10 * n;
    for (i = 0; i < 5; ++i) {
        look[INK_FLOOR + i] = swap[i];
        look[INK_PLASTER + i] = swap[5 + i];
    }
}

static void piece(const u8 *o)
{
    static piece_t p;
    u8 y, n, rows;

    memcpy(&p, pieces + o[0], sizeof p);
    if (!p.page)
        return;
    ZXN_NEXTREGA(REG_MMU3, p.page);
    b_src = WIN3 + p.at;
    y = o[2] << 3;
    rows = p.h;
    if (y + rows > VIEW_H)
        rows = VIEW_H - y;
    b_width = p.w;
    if ((u16)(o[1] << 3) + p.w > 192)
        b_width = 192 - (o[1] << 3);
    b_skip = p.w - b_width;
    b_step = 256 - b_width;
    while (rows) {
        n = 32 - (y & 31);
        if (n > rows)
            n = rows;
        to_page((bank_next << 1) + (y >> 5));
        b_dst = WIN2 + ((u16)(y & 31) << 8) + (o[1] << 3);
        b_rows = n;
        piece_copy();
        b_src += (u16)n * p.w;
        y += n;
        rows -= n;
    }
}

/* The room, on the picture that is not shown. */
void world_room(void)
{
    static const u8 outlines[5] = OUTLINES;
    const u8 *o = AT(AT_ROOMS - 2) + 2 * g.room, *k;
    u8 i, n;

    bank_next = bank == 9 ? SPARE : 9;
    have = 0;
    for (i = 0; i < 6; ++i) {
        to_page((bank_next << 1) + i);
        memset(WIN2, 0, 0x2000);
    }
    if (show.dark)
        return;
    look_set();
    o = AT(o[0] | o[1] << 8) + 1;
    o += 1 + 4 * o[0];
    o += 1 + o[0];
    for (n = *o++; n; --n, o += 3) {
        k = memchr(outlines, o[0], 5);
        if (!k) {
            piece(o);
            continue;
        }
        for (i = 0; i < 4; ++i) {
            ZXN_NEXTREGA(REG_MMU3, PAGE_BASES + 4 * (u8)(k - outlines) + i);
            to_page((bank_next << 1) + i);
            b_src = WIN3;
            b_dst = WIN2;
            b_rows = 32;
            look_copy();
        }
    }
}

void world_scene(void)
{
    if (g.room) {
        cam_x = 8;
        cam_y = 0;
        world_room();
    } else {
        cam_x = to_x;
        cam_y = to_y;
        have = 0;
        world_follow();
    }
}

/* While the beam is outside the window. */
void world_scroll(void)
{
    u8 y = (u16)(cam_y + 192 - VIEW_Y) % 192;

    if (bank != bank_next) {
        bank = bank_next;
        ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, bank);
    }
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_X, (u8)(cam_x - VIEW_X));
    ZXN_NEXTREGA(REG_LAYER_2_OFFSET_Y, y);
}
