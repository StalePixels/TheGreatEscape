/* The searchlights: bright circles on the ULA screen, which the hardware adds to the colours of
 * Layer 2. The original colours cells of 8 x 8. Here a light is round and goes by pixels. */
#include <string.h>
#include <arch/zxn.h>

#include "view.h"

#define R 40                            /* the size of a light: 10 cells, as in the original */

typedef struct {
    s16 x, y;                           /* its middle in the window */
} light_t;

static light_t lights[3];
static u8 count;
static u16 last[3][2], next[3][2];      /* the middles on the map, before and after the pass */
static u8 last_count;
static u8 some[VIEW_H];                 /* this row has light on the screen. See light_draw */
static const u8 half[R] = { 40, 40, 40, 40, 40, 40, 39, 39, 39, 39, 39, 38, 38, 38, 37, 37, 37, 36, 36, 35, 35, 34, 33, 33, 32, 31,
    30, 29, 28, 27, 26, 25, 24, 22, 21, 19, 17, 15, 12, 9 };

static u8 *rows[VIEW_H];                /* where each row of the window is on the ULA screen */

void lights_start(void)
{
    u8 i, y;

    for (i = 0; i < VIEW_H; ++i) {
        y = i + VIEW_Y;
        rows[i] = WIN2 + (((u16)(y & 0xC0) << 5) | ((u16)(y & 7) << 8) | ((y & 0x38) << 2)) + (VIEW_X >> 3);
    }
}

void lights_clear(void)
{
    u8 y;

    ZXN_NEXTREG(REG_MMU2, PAGE_ULA);
    for (y = 0; y < VIEW_H; ++y)
        if (some[y]) {
            some[y] = 0;
            memset(rows[y], 0, VIEW_W >> 3);
        }
    last_count = count = 0;
}

/* After a pass: where the lights go. */
static void lights_next(void)
{
    u8 i, n = g.beam == NONE ? 3 : 1;
    const u8 *p = tab.lights;

    for (i = 0; i < n; ++i, p += 7) {
        last[i][0] = next[i][0];
        last[i][1] = next[i][1];
        next[i][0] = ((u16)(n == 3 ? p[0] : g.beam_x) << 3) + 64;
        next[i][1] = ((u16)(n == 3 ? p[1] : g.beam_y) << 3) + 64;
        if (n != last_count || (u16)(next[i][0] - last[i][0] + 24) > 48) {
            last[i][0] = next[i][0];
            last[i][1] = next[i][1];
        }
    }
    last_count = n;
}

static u8 at_night(void)
{
    return g.night && !g.room;
}

void lights_pass(void)
{
    if (at_night())
        lights_next();
    else
        last_count = 0;
}

u8 lit(s16 x, s16 y)
{
    u8 i, dy;
    s16 d;
    const light_t *l = lights;

    for (i = count; i; --i, ++l) {
        d = y - l->y;
        if (d < 0)
            d = -d - 1;
        if (d >= R)
            continue;
        dy = d;
        d = x - l->x;
        if (d < 0)
            d = -d;
        if (d < half[dy])
            return 1;
    }
    return 0;
}

/* Bits of a row from pixel a to before b. */
static void span(u8 *row, u8 a, u8 b)
{
    static const u8 from[8] = { 0xFF, 0x7F, 0x3F, 0x1F, 0x0F, 7, 3, 1 };
    u8 i = a >> 3, j = b >> 3;

    if (i == j) {
        row[i] |= from[a & 7] & ~from[b & 7];
        return;
    }
    row[i] |= from[a & 7];
    while (++i < j)
        row[i] = 0xFF;
    if (b & 7)
        row[i] |= ~from[b & 7];
}

/* Draws the part of light l that is in the window. A row that has no light of this picture yet
 * is cleared first. */
static void light_draw(const light_t *l)
{
    s16 a = l->y - R, b;
    u8 y = a < 0 ? 0 : a, n = (l->y + R > VIEW_H ? VIEW_H : l->y + R) - y, w, from, to;
    s16 k = (s16)y - l->y;

    for (; n; --n, ++y, ++k) {
        w = half[k < 0 ? (u8)(-k - 1) : (u8)k];
        a = l->x - w;
        b = l->x + w;
        from = a < 0 ? 0 : a > VIEW_W ? VIEW_W : a;
        to = b < 0 ? 0 : b > VIEW_W ? VIEW_W : b;
        if (from >= to)
            continue;
        if (some[y] != 2)
            memset(rows[y], 0, VIEW_W >> 3);
        some[y] = 2;                    /* light of this picture */
        span(rows[y], from, to);
    }
}

void lights_make(u8 part)
{
    light_t *l = lights;
    u8 i, y, same = count == last_count;
    s16 x0, y0;

    if (!last_count) {
        if (count)
            lights_clear();
        return;
    }
    count = last_count;
    for (i = 0; i < count; ++i, ++l) {
        x0 = last[i][0] + (((s16)(next[i][0] - last[i][0]) * part) >> 4) - cam_x;
        y0 = last[i][1] + (((s16)(next[i][1] - last[i][1]) * part) >> 4) - cam_y;
        if (x0 != l->x || y0 != l->y)
            same = 0;
        l->x = x0;
        l->y = y0;
    }
    if (same)
        return;
    ZXN_NEXTREG(REG_MMU2, PAGE_ULA);
    for (i = count, l = lights; i; --i, ++l)
        if (l->x > -R && l->x < VIEW_W + R && l->y > -R && l->y < VIEW_H + R)
            light_draw(l);
    for (y = 0; y < VIEW_H; ++y)
        if (some[y] && !--some[y])      /* 1: light of the last picture only */
            memset(rows[y], 0, VIEW_W >> 3);
}
