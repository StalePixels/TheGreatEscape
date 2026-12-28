/* Main memory: the rules and the view ask here. */
#include <arch/zxn.h>
#include "mask.h"

u8 mask_x, mask_y, mask_h;
#define PAGE ((const masks_t *)0x6000)

static u8 near_list[58], near_count = NONE;     /* NONE: all */

void masks_window(u8 x0, u8 x1, u8 y0, u8 y1)
{
    const u8 *m = PAGE->camp[0];
    u8 i;

    near_count = NONE;
    if (g.room || x1 == 255)
        return;
    ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
    near_count = 0;
    for (i = 0; i < 58; ++i, m += 8)
        if (m[1] <= x1 && m[2] >= x0 && m[3] <= y1 && m[4] >= y0)
            near_list[near_count++] = i;
}

u8 masks_find(near_t *to, u8 x0, u8 x1, u8 y0, u8 y1)
{
    const u8 *m, *list = 0;
    u8 n = 58, i, got = 0, high = mask_h ? mask_h - 1 : 0;

    ZXN_NEXTREG(REG_MMU3, PAGE_MASKS);
    if (g.room) {
        list = AT(AT_ROOMS - 2) + 2 * g.room;
        list = AT(list[0] | list[1] << 8) + 1;
        list += 1 + 4 * list[0];
        n = *list++;
    } else if (near_count != NONE) {
        n = near_count;
    }
    m = PAGE->camp[0];
    for (i = 0; i < n; ++i) {
        if (list)
            m = PAGE->room[*list++];
        else if (near_count != NONE)
            m = PAGE->camp[near_list[i]];
        if (m[1] <= x1 && m[2] >= x0 && m[3] <= y1 && m[4] >= y0 && mask_x > m[5] && mask_y >= m[6] && high < (list ? 32 : m[7])) {
            to->x0 = m[1];
            to->x1 = m[2];
            to->y0 = m[3];
            to->y1 = m[4];
            to->width = PAGE->width[m[0]];
            to->tiles = (const u8 *)0x6000 + PAGE->from[m[0]];
            ++to;
            if (++got == MASKS_MOST)
                break;
        }
        m += 8;
    }
    return got;
}

u8 mask_byte(u8 x, u8 y, u8 row)
{
    near_t found[MASKS_MOST];
    const near_t *p = found;
    u8 v = 0xFF, t, n;

    near_count = NONE;
    n = masks_find(found, x, x, y, y);
    for (; n; --n, ++p) {
        t = p->tiles[(u16)(y - p->y0) * p->width + (u8)(x - p->x0)];
        if (t)
            v &= PAGE->shapes[t][row];
    }
    return v;
}
