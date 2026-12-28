/* People and things: a list from back to front after each pass, and sprites for each picture.
 *
 * Someone has 4 sprites of 16 x 16 with 16 colours. There are two sets of patterns: one shows
 * while the other gets the next picture. A pattern is sent only when it is another one than the
 * set has. When something nearer hides a part, those pixels are taken out first. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "view.h"

#define MOST 16                         /* 8 people and 8 things */

typedef struct {
    u16 x, y;                           /* on the map, before the pass */
    s8 dx, dy;                        /* and the way to the place after it */
    u8 pic;                             /* 0x80 + thing */
    u8 flip, wide, tall;
    u8 group;
    u16 depth;                          /* what hides him depends on it */
    u8 nears;
    near_t near[MASKS_MOST];
} figure_t;

static figure_t list[MOST];
static u8 count;
static u16 last_x[8], last_y[8];
static u8 last_who[8];
static u8 set;                          /* 0 or 1: the patterns that are made now */
/* What each group of patterns has: the picture, and when parts are taken out also the place and
 * the depth. 0xFF: nothing yet. */
typedef struct {
    u8 pic, flip;
    u16 x, y;                           /* 0xFFFF: nothing is taken out */
    u16 depth;
} has_t;
static has_t has[2][MOST];
static u8 attr[MOST * 4][5];
static u8 used, used_before;
static u8 cover[6][40];
static u8 cut[4][128];
static u8 wide_room[1279];              /* the table of tile_cover: 4 of 256, on a page */
u8 wide_high;

static const u8 groups[38] = { 4, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 3, 3, 3, 3, 3, 3,
    1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2 };
#define THING_GROUP 5
#define AT_NIGHT 6

void figures_start(void)
{
    u8 *p = (u8 *)(((u16)wide_room + 255) & 0xFF00);
    u8 n, b = 0;

    wide_high = (u16)p >> 8;
    do
        for (n = 0; n < 4; ++n)
            p[((u16)n << 8) + b] = (b << (n << 1) & 0x80 ? 0xF0 : 0) | (b << (n << 1) & 0x40 ? 0x0F : 0);
    while (++b);
    memset(has, NONE, sizeof has);
}

/* The masks that can hide f on his way. */
static void nears_find(figure_t *f)
{
    u16 x = f->x, y = f->y;
    u8 a = x >> 3, b = (u16)(x + f->wide + 7) >> 3, c = y >> 3, d = (u16)(y + f->tall - 1) >> 3;

    x += f->dx;
    y += f->dy;
    if ((u8)(x >> 3) < a)
        a = x >> 3;
    if ((u8)((x + f->wide + 7) >> 3) > b)
        b = (x + f->wide + 7) >> 3;
    if ((u8)(y >> 3) < c)
        c = y >> 3;
    if ((u8)((y + f->tall - 1) >> 3) > d)
        d = (y + f->tall - 1) >> 3;
    f->depth = (u16)mask_x << 8 | mask_y;
    f->nears = masks_find(f->near, a, b, c, d);
}

static void add_actor(u8 i, u8 fresh)
{
    actor_t *a = actors + i;
    figure_t *f = list + count;
    s16 d;
    u8 n = a->dress + (a->pose & 0x7F);

    if (n > 37)
        return;
    f->pic = n;
    f->flip = a->pose & 0x80;
    f->wide = n == 0 || (n > 1 && n < 10) || n > 21 ? 16 : 24;
    f->tall = 32;
    f->group = groups[n];
    f->x = a->sx;
    f->y = a->sy;
    f->dx = f->dy = 0;
    if (!fresh && last_who[i] == a->who) {
        d = a->sx - last_x[i];
        if (d >= -24 && d <= 24) {
            f->dx = d;
            f->x = last_x[i];
        }
        d = a->sy - last_y[i];
        if (d >= -24 && d <= 24) {
            f->dy = d;
            f->y = last_y[i];
        }
    }
    if (g.room) {
        mask_x = a->x;
        mask_y = a->y;
        mask_h = a->h;
    } else {
        mask_x = (u16)(a->x + 4) >> 3;
        mask_y = a->y >> 3;
        mask_h = a->h >> 3;
    }
    nears_find(f);
    ++count;
}

static void add_thing(const u8 *p)
{
    figure_t *f = list + count;

    f->pic = 0x80 | (p[0] & 15);
    f->flip = 0;
    f->wide = f->tall = 16;
    f->group = THING_GROUP;
    f->x = (u16)p[5] << 3;
    f->y = (u16)p[6] << 3;
    f->dx = f->dy = 0;
    mask_x = p[2];
    mask_y = p[3];
    mask_h = p[4];
    nears_find(f);
    ++count;
}

/* From back to front, by the rule of the original: who has more x and more y is behind. */
void figures_list(u8 fresh)
{
    static u8 who[8 + THINGS];          /* people, then 0x80 + thing. NONE: is in the list */
    static u16 xs[8 + THINGS], ys[8 + THINGS];
    const u8 *p;
    actor_t *a;
    u8 i, best, n = 0, people;
    u16 x, y;

    count = 0;
    if (fresh)
        memset(has, NONE, sizeof has);
    masks_window(g.map_x > 4 ? g.map_x - 4 : 0, g.map_x < 220 ? g.map_x + 28 : 254, g.map_y > 5 ? g.map_y - 5 : 0, g.map_y + 20);
    for (i = 0, a = actors; i < 8; ++i, ++a)
        if (a->mode != NONE && a->who != NONE) {
            who[n] = i;
            xs[n] = a->x;
            ys[n++] = a->y;
        }
    people = n;
    for (i = 0, p = AT(AT_THINGS); i < THINGS; ++i, p += 7)
        if (p[1] & 0x80) {
            who[n] = 0x80 | i;
            xs[n] = (u16)p[2] << 3;
            ys[n++] = (u16)p[3] << 3;
        }
    while (count < MOST) {
        x = y = 0;
        best = NONE;
        for (i = 0; i < n; ++i) {
            if (who[i] == NONE)
                continue;
            if (i < people ? xs[i] + 4 >= x && ys[i] + 4 >= y : xs[i] > x && ys[i] > y) {
                best = i;
                x = xs[i];
                y = ys[i];
            }
        }
        if (best == NONE)
            break;
        i = who[best];
        who[best] = NONE;
        if (i & 0x80)
            add_thing(AT(AT_THINGS) + 7 * (i & 15));
        else
            add_actor(i, fresh);
    }
    for (i = 0, a = actors; i < 8; ++i, ++a) {
        last_who[i] = a->who;
        last_x[i] = a->sx;
        last_y[i] = a->sy;
    }
}

/* What hides f, for the 6 x 5 cells from cell x, y on. 0: nothing. His own pixels start in
 * column 1, so the others can have anything. */
static u8 cover_make(const figure_t *f, u8 x, u8 y)
{
    const near_t *n = f->near;
    const u8 *t, *row;
    u8 i, c, r, c0, c1, r0, r1, some = 0, right = f->wide == 16 ? 3 : 4;

    for (i = f->nears; i; --i, ++n) {
        if (n->x0 > (u8)(x + right) || n->x1 <= x || n->y0 > (u8)(y + 4) || n->y1 < y)
            continue;
        if (!some) {
            some = 1;
            memset(cover, 0xFF, sizeof cover);
        }
        c0 = n->x0 > x ? n->x0 - x : 1;
        c1 = n->x1 < (u8)(x + right) ? n->x1 - x : right;
        r0 = n->y0 > y ? n->y0 - y : 0;
        r1 = n->y1 < (u8)(y + 4) ? n->y1 - y : 4;
        row = n->tiles + (u16)(y + r0 - n->y0) * n->width + (u8)(x + c0 - n->x0);
        for (r = r0; r <= r1; ++r, row += n->width)
            for (c = c0, t = row; c <= c1; ++c, ++t)
                if (*t)
                    cover_and(cover[c] + (r << 3), ((const masks_t *)WIN3)->shapes[*t]);
    }
    return some;
}

/* Sends a pattern of 128 bytes to the sprites, as pattern `to`. */
static void pattern_send(const u8 *from, u8 to)
{
    /* the port takes the number of a pattern of 256 bytes, and bit 7 is its second half */
    z80_outp(0x303B, (to >> 1) | (to & 1 ? 0x80 : 0));
    z80_otir((void *)from, 0x5B, 128);
}

void figures_make(u8 part)
{
    figure_t *f = list;
    has_t *old;
    u8 (*a)[5] = attr;
    const u8 *src;
    u16 x, y;
    s16 px, py;
    u8 i, k, n, step, base, page, flip, cx, tiles, group, night = show.light == 0x41 || show.light == 5 || show.light == 1;

    set ^= 1;
    for (i = 0; i < count; ++i, ++f) {
        x = f->x + ((s16)(f->dx * (s8)part) >> 4);
        y = f->y + ((s16)(f->dy * (s8)part) >> 4);
        px = x - cam_x;
        py = y - cam_y;
        if (g.room) {
            /* a room is at 116, 234 of the map */
            px -= 0x74 * 8;
            py -= 0xEA * 8;
        }
        if (px <= -32 || px >= VIEW_W || py <= -32 || py >= VIEW_H)
            continue;
        flip = f->flip;
        base = (set << 6) + (i << 2);
        tiles = f->pic & 0x80 ? 1 : 4;
        if (f->pic & 0x80) {
            page = PAGE_SMALL;
            src = WIN3 + SMALL_THINGS + ((u16)(f->pic & 15) << 7);
        } else {
            page = PAGE_FIGURES + (f->pic >> 4);
            src = WIN3 + ((u16)(f->pic & 15) << 9);
        }
        step = f->wide == 16 ? 2 : 1;   /* only the left half of 32 x 32 */
        k = 0;
        cx = (u8)(x >> 3) - 1;
        old = has[set] + i;
        if (f->nears && old->pic == f->pic && old->flip == flip && old->x == x && old->y == y && old->depth == f->depth)
            k = 2;                      /* the same as this set has */
        else if (f->nears) {
            ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
            k = cover_make(f, cx, y >> 3);
        }
        ZXN_NEXTREGA(REG_MMU3, page);
        if (k == 2) {
            ;
        } else if (k) {
            b_shift = x & 7;
            b_flip = flip;
            for (n = 0; n < tiles; n += step) {
                b_src = src + ((u16)n << 7);
                b_dst = cut[n];
                /* the column of the cover where the sprite starts */
                b_cover = cover[!flip ? 1 + ((n & 1) << 1) : f->wide == 16 ? 1 + ((n & 1) << 1) : n & 1 ? 0 : 2] + (y & 7) + ((n >> 1) << 4);
                tile_cover();
            }
            for (n = 0; n < tiles; n += step)
                pattern_send(cut[n], base + n);
            old->pic = f->pic;
            old->flip = flip;
            old->x = x;
            old->y = y;
            old->depth = f->depth;
        } else if (old->pic != f->pic || old->x != 0xFFFF) {
            for (n = 0; n < tiles; n += step)
                pattern_send(src + ((u16)n << 7), base + n);
            old->pic = f->pic;
            old->x = 0xFFFF;
        }
        group = f->group;
        if (night && !(show.light == 0x41 && lit(px + (f->wide >> 1), py + (f->tall >> 1))))
            group += AT_NIGHT;
        px += VIEW_X + 32;
        py += VIEW_Y + 32;
        for (n = 0; n < tiles; n += step) {
            s16 qx = px;

            if (f->wide == 16) {
                ;
            } else if (!flip) {
                qx += (n & 1) << 4;
            } else {
                qx += n & 1 ? -8 : 8;
            }
            (*a)[0] = qx;
            (*a)[1] = py + ((n >> 1) << 4);
            (*a)[2] = group << 4 | (flip ? 8 : 0) | ((u8)(qx >> 8) & 1);
            k = base + n;
            (*a)[3] = 0xC0 | (k >> 1);
            (*a)[4] = 0x80 | (k & 1) << 6;
            ++a;
        }
    }
    used = a - attr;
}

/* The attributes, for all sprites of this picture. Those of the last one that are over go off. */
void figures_send(void)
{
    static u8 off[5] = { 0, 0, 0, 0x40, 0 };
    u8 n;

    z80_outp(0x303B, 0);
    for (n = 0; n < used; ++n)
        z80_otir((void *)attr[n], 0x57, 5);
    for (; n < used_before; ++n)
        z80_otir(off, 0x57, 5);
    used_before = used;
}
