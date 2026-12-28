/* The night: three searchlights, and the hero who hides from them. */
#include "rules.h"

static void light_moves(u8 *p)
{
    const u8 *way = tab.lights + (u16)((p[5] | p[6] << 8) - 0xAD29);
    u8 n;

    if (--p[2]) {
        n = p[3];
        if (p[4] & 0x80)
            n ^= 2;
        p[1] += n < 2 ? -1 : 1;
        p[0] += n == 0 || n == 3 ? -2 : 2;
        return;
    }
    n = p[4];
    if (n & 0x80) {
        n &= 0x7F;
        if (n) {
            --p[4];
            --n;
        } else {
            p[4] = 0;
        }
    } else {
        p[4] = ++n;
    }
    way += 2 * n;
    if (*way == NONE) {                         /* the end of the path: back the same way */
        --p[4];
        p[4] |= 0x80;
        way -= 2;
    }
    p[2] = way[0];
    p[3] = way[1];
}

static void light_finds(const u8 *p)
{
    if ((u8)(p[0] + 5) >= (u8)(g.map_x + 12) || (u8)(p[0] + 10) < (u8)(g.map_x + 10))
        return;
    if ((u8)(p[1] + 5) >= (u8)(g.map_y + 10) || (u8)(g.map_y + 6) >= (u8)(p[1] + 12))
        return;
    if (g.beam == 31)
        return;
    g.beam = 31;
    g.beam_x = p[0];
    g.beam_y = p[1];
    g.bell = 0;
    morale_down(10);
}

static u8 one_nearer(u8 v, u8 to)
{
    return v < to ? v + 1 : v > to ? v - 1 : v;
}

void lights_step(void)
{
    u8 i;

    if (g.beam == NONE) {
        for (i = 0; i < 21; i += 7) {
            light_moves(tab.lights + i);
            light_finds(tab.lights + i);
        }
    } else if (g.room) {
        g.beam = NONE;
    } else if (g.beam == 31) {
        g.beam_x = one_nearer(g.beam_x, g.map_x + 4);
        g.beam_y = one_nearer(g.beam_y, g.map_y);
    }
}

/* The hero is in the window. The original counts in cells. */
static u8 hero_seen(void)
{
    const u8 *s = TAB_SHAPES + 6 * (hero.dress + (hero.pose & 0x7F));
    u8 x = eighth(hero.sx), w = (u8)(x + s[0]);
    u16 top = (u16)g.map_y << 3, low = hero.sy + s[1];

    return x < (u8)(g.map_x + 24) && w > g.map_x &&
        hero.sy < (u16)(u8)(g.map_y + 17) << 3 && low > top;
}

/* While a light has him, he gets away when something hides the middle of him for 31 passes. */
void hide_check(void)
{
    u8 x, y, i;

    if (g.beam == NONE || !hero_seen())
        return;
    if (g.room) {
        mask_x = hero.x;
        mask_y = hero.y;
        mask_h = hero.h;
    } else {
        mask_x = eighth_up(hero.x);
        mask_y = eighth(hero.y);
        mask_h = eighth(hero.h);
    }
    x = eighth(hero.sx) + 1;
    y = eighth(hero.sy) + 1;
    for (i = 4; i < 12; ++i)
        if (mask_byte(x, y + (i >> 3), i & 7)) {
            g.beam = 31;
            return;
        }
    if (--g.beam == NONE)
        light_choose();
}
