/* Movement: steps, walls, people in the way, doors, and the window that follows the hero. */
#include "rules.h"

static u8 pose;

/* --- walls ------------------------------------------------------------------------------- */

static u8 walls_room(void)
{
    const u8 *p = AT(AT_ROOMS - 2) + 2 * g.room, *b;
    u8 n, x = g.x, y = g.y;

    p = AT(p[0] | p[1] << 8);
    b = AT(AT_SIZES) + 4 * p[0];
    if (b[0] < x || b[1] + 4 >= x || (u8)(b[2] - 4) < y || b[3] >= y)
        return 1;
    n = p[1];
    for (p += 2; n; --n, p += 4)
        if (x >= p[0] && x < p[1] && y >= p[2] && y < p[3])
            return 1;
    return 0;
}

static u8 walls_outdoors(void)
{
    const u8 *w = tab.walls;
    u8 i;

    for (i = 24; i; --i, w += 6)
        if (g.x >= ((u16)w[0] << 3) + 2 && g.x < ((u16)w[1] << 3) + 4 &&
            g.y >= (u16)w[2] << 3 && g.y < ((u16)w[3] << 3) + 4 &&
            g.h >= (u16)w[4] << 3 && g.h < ((u16)w[5] << 3) + 2)
            return 1;
    return 0;
}

/* `me` at g.x, g.y, g.h is in a wall. Then he tries the other axis first. */
u8 blocked(void)
{
    if (!(g.room ? walls_room() : walls_outdoors()))
        return 0;
    me->y_first ^= 1;
    return 1;
}

/* --- people and things in the way ------------------------------------------------------------ */

static u8 close(u16 a, u16 b)
{
    return (u16)(a + 4 - b) <= 8;
}

/* A stove goes along y, the crate along x, up to 7 from its middle. */
static void push(actor_t *a)
{
    u8 way = me->facing, mid = 35, v;

    if (a->who == 28) {
        way ^= 1;
        mid = 54;
        v = a->x;
    } else {
        v = a->y;
    }
    if (way == 0) {
        if (v != mid)
            v += v < mid ? 1 : -1;
    } else if (way == 1) {
        if (v != mid + 7)
            ++v;
    } else if (way == 2) {
        v = mid - 7;
    } else if (v != mid - 7) {
        --v;
    }
    if (a->who == 28)
        a->x = (a->x & 0xFF00) | v;
    else
        a->y = (a->y & 0xFF00) | v;
}

u8 touched(void)
{
    static const u8 walk[4] = WALK_KEYS;
    actor_t *a;
    s16 up;

    for (a = actors; a < actors + 8; ++a) {
        if (a->mode & BUSY || !close(g.x, a->x) || !close(g.y, a->y))
            continue;
        up = (u8)((u8)g.h - (u8)a->h);
        if ((u8)g.h < (u8)a->h)
            up = (u8)-up;
        if (up >= 24)
            continue;
        if ((me->mode & 15) == HUNTS && a == &hero) {
            if (g.bribed != me->who)
                to_cell();
            take_bribe();
        }
        if (a->who >= 26)
            push(a);
        if ((a->input & 0x7F) && (a->facing ^ 2) != me->facing) {
            me->input = 0x80;
        } else {
            me->input = walk[(me->facing - 1) & 3] | 0x80;      /* he turns to his left */
            me->y_first = me->facing & 1;
        }
        me->wait = 5;
        return 1;
    }
    return 0;
}

/* --- doors ------------------------------------------------------------------------------------ */

static u8 locked(void)
{
    u8 i, n = g.door & 0x7F;

    for (i = 0; i < 9; ++i)
        if ((tab.locks[i] & 0x7F) == n) {
            if (!(tab.locks[i] & 0x80))
                return 0;
            say(5, n);
            return 1;
        }
    return 0;
}

/* The place that is tried is at a door outdoors. 1: it is. 2: only just not, on the last
 * test. The original takes that for a door in one place. */
static u8 near_axis(u16 v, u8 at)
{
    u16 mid = (u16)at << 2;
    u8 up = (u8)mid == 0;                       /* a carry that the original does not clear */

    if (v < mid - 3 + up)
        return 0;
    mid += 3 + up;
    return v < mid ? 1 : v == mid ? 2 : 0;
}

u8 door_near(const u8 *door)
{
    u8 n = near_axis(g.x, door[1]);

    return n == 1 ? near_axis(g.y, door[2]) : n;
}

static void doors_try(void)
{
    const u8 *d;
    u8 i, *p;

    if (!g.room) {
        d = AT(AT_DOORS) + (me->facing < 2 ? 0 : 4);
        for (i = 0; i < 16; ++i, d += 8)
            if ((*d & 3) == me->facing && door_near(d) == 1) {
                g.door = i;
                if (locked())
                    return;
                me->room = *d >> 2;
                go_through(me, (*d & 3) < 2 ? d + 5 : d - 3);
            }
        return;
    }
    for (p = g.doors; *p != NONE; ++p) {
        g.door = *p;
        d = door_at(*p);
        if ((*d & 3) != (me->facing & 3))
            continue;
        if ((u8)(d[1] - 3) >= (u8)g.x || (u8)(d[1] + 3) < (u8)g.x || (u8)(d[2] - 3) >= (u8)g.y || (u8)(d[2] + 3) < (u8)g.y)
            continue;
        if (locked())
            return;
        me->room = *d >> 2;
        go_through(me, *p & 0x80 ? d - 3 : d + 5);
    }
}

/* --- steps --------------------------------------------------------------------------------------- */

/* `me` goes to g.x, g.y, g.h when nothing is there. */
static u8 tries(void)
{
    me->stuck = 1;
    me->shown = 1;
    if (me == &hero && g.hands)
        doors_try();
    if (!(me == &hero && (hero.mode & 3) == CUTS) && blocked())
        return 0;
    if (me->who < 26 && touched())
        return 0;
    me->stuck = 0;
    me->x = g.x;
    me->y = g.y;
    me->h = g.h;
    me->pose = pose;
    place(me, g.x, g.y, g.h);
    return 1;
}

static void moves(void)
{
    const signed char *f;
    const u8 *m = MOVE(me->move);
    u8 n, back = me->frame & 0x80;

    if (me->input & 0x80) {
        me->input &= 0x7F;
        n = NONE;
    } else {
        n = me->frame & 0x7F;
        if (back ? !n : n == *m)
            n = NONE;
    }
    if (n == NONE) {
        n = TAB_TURNS[me->facing * 9 + me->input];
        back = n & 0x80;
        m = TAB_MOVES + (u8)(n << 1);
        me->move = m[0] | m[1] << 8;
        m = MOVE(me->move);
        if (back) {
            /* The way back starts with the last picture and the first step, as in the original. */
            me->frame = *m | 0x80;
            me->facing = m[1];
            pose = m[3 + 4 * *m];
            n = 0;
        } else {
            me->frame = n = 0;
            me->facing = m[2];
        }
    } else if (back) {
        pose = m[3 + 4 * n];
    }
    f = (const signed char *)m + 4 + 4 * n;
    if (back) {
        g.x = me->x - f[0];
        g.y = me->y - f[1];
        g.h = me->h - f[2];
        if (tries())
            --me->frame;
    } else {
        pose = f[3];
        g.x = me->x + f[0];
        g.y = me->y + f[1];
        g.h = me->h + f[2];
        if (tries())
            ++me->frame;
    }
}

void all_move(void)
{
    u8 i;

    for (i = 0; i < 8; ++i) {
        me = actors + i;
        if (me->mode == NONE)
            continue;
        me->mode |= BUSY;
        moves();
        if (me->mode != NONE)
            me->mode &= ~BUSY;
    }
}

/* --- the window ------------------------------------------------------------------------------------ */

/* The window goes 4 pixels across and 2 down for a step of the hero, in a pattern of four. */
void map_follow(void)
{
    u8 way = MOVE(hero.move)[3];

    if (g.room || hero.stuck || way == NONE)
        return;
    if (hero.frame & 0x80)
        way ^= 2;
    if (g.map_x == (way == 0 || way == 3 ? 192 : 0) || g.map_y == (way < 2 ? 124 : 0))
        return;
    g.part = (g.part + (way < 2 ? 1 : -1)) & 3;
    g.part_shown = g.part;
    switch (way) {
    case 0:
        if (!g.part)
            ++g.map_y;
        else if (g.part & 1)
            ++g.map_x;
        break;
    case 1:
        if (!g.part) {
            ++g.map_y;
            --g.map_x;
        } else if (g.part == 2) {
            --g.map_x;
        }
        break;
    case 2:
        if (g.part == 3)
            --g.map_y;
        else if (!(g.part & 1))
            --g.map_x;
        break;
    default:
        if (g.part & 1)
            ++g.map_x;
        if (g.part == 3)
            --g.map_y;
    }
}
