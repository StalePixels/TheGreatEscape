/* People come to the screen, leave it, and walk while nobody sees them. */
#include "rules.h"

/* From map place to the byte that the original keeps for it. */
static u8 below(u8 v, u8 n)
{
    return v > n ? v - n : 0;
}

static u8 above(u8 v, u8 n)
{
    return (u8)(v + n) < v ? 0xFF : v + n;
}

static void person_comes(u8 *p)
{
    actor_t *a;
    const u8 *kind;
    u8 *at, *r;
    u8 who, k;

    for (a = actors + 1; a->who != NONE; )
        if (++a == actors + 8)
            return;
    me = a;
    if (p[1]) {
        g.x = p[2];
        g.y = p[3];
        g.h = p[4];
    } else {
        g.x = (u16)p[2] << 3;
        g.y = (u16)p[3] << 3;
        g.h = (u16)p[4] << 3;
    }
    if (touched() || blocked())
        return;
    p[0] |= 0x40;
    who = p[0] & 31;
    a->who = who;
    a->mode = 0;
    kind = TAB_KINDS + (!who ? 0 : who < 16 ? 4 : who < 20 ? 8 : 12);
    a->dress = (u8)(kind[2] - 0x22) / 6;        /* 0xCE22 is the first picture */
    a->x = g.x;
    a->y = g.y;
    a->h = g.h;
    a->room = g.room;
    if (g.room) {
        blip(BLIP_COMES);
        blip(BLIP_DOOR);
    }
    a->route = p[5];
    a->step = p[6];
    /* The first aim of a walk without one goes in the list, and his own step stays: a fault
     * of the original. */
    r = p + 5;
    while (*r) {
        g.off_screen = NONE;
        k = target(r, &at);
        if (k != NONE) {
            if (k)
                a->mode |= TO_DOOR;
            a->to_x = at[0];
            a->to_y = at[1];
            break;
        }
        r = &a->route;
        route_end(r);
    }
    a->wait = a->y_first = a->stuck = 0;
    place_again(a);
    behave();
}

void people_near(void)
{
    u8 *p = AT(AT_PEOPLE);
    u8 i, x, y, left = below(g.map_x, 8), up = below(g.map_y, 8);

    for (i = 26; i; --i, p += 7) {
        if (p[0] & 0x40 || p[1] != g.room)
            continue;
        if (!g.room) {
            y = -p[2] - p[3] - p[4];
            x = (u8)(0x40 + p[3] - p[2]) << 1;
            if (y <= up || y > above(up, 32) || x <= left || x > above(left, 40))
                continue;
        }
        person_comes(p);
    }
}

void people_far(void)
{
    u8 x, y, left = below(g.map_x, 9), up = below(g.map_y, 9);
    actor_t *a;

    for (a = actors + 1; a < actors + 8; ++a) {
        if (a->who == NONE)
            continue;
        y = eighth_up(a->sy);
        x = eighth(a->sx);
        if (a->room != g.room || y <= up || y > above(up, 34) || x <= left || x > above(left, 42))
            person_leaves(a);
    }
}

void person_leaves(actor_t *a)
{
    u8 who = a->who;
    u8 *p;

    if (who == NONE)
        return;
    a->who = a->mode = NONE;
    a->wait = a->y_first = a->stuck = 0;
    if (who >= 26) {
        p = AT(AT_MOVABLE) + (who == 26 ? 0 : who == 27 ? 18 : 9);
        p[0] = a->x;
        p[1] = a->x >> 8;
        p[2] = a->y;
        p[3] = a->y >> 8;
        p[4] = a->h;
        p[5] = a->h >> 8;
        return;
    }
    p = AT(AT_PEOPLE) + 7 * who;
    p[0] &= ~0x40;
    p[1] = a->room;
    if (a->room) {
        p[2] = a->x;
        p[3] = a->y;
        p[4] = a->h;
    } else {
        p[2] = eighth_up(a->x);
        p[3] = eighth_up(a->y);
        p[4] = eighth_up(a->h);
    }
    if (who >= 16 && who < 20) {
        a->route = NONE;                        /* a dog goes round in its own part */
        a->step = who < 18 ? 0 : 24;
    }
    p[5] = a->route;
    p[6] = a->step;
}

/* v goes to `to` by at most n. 1: it is there. */
static u8 nearer(u8 *v, u8 to, u8 n)
{
    u8 d;

    if (*v == to)
        return 1;
    if (*v < to) {
        d = to - *v;
        *v += d < n ? d : n;
    } else {
        d = *v - to;
        *v -= d < n ? d : n;
    }
    return 0;
}

/* One person who is not on the screen goes one step. The next pass takes the next. */
void walk_far(void)
{
    u8 *p, *r, *at;
    u8 c, k, n, half;

    g.off_screen = NONE;
    if (++g.walker == 26)
        g.walker = 0;
    p = AT(AT_PEOPLE) + 7 * g.walker;
    g.off_screen = g.walker;
    if (p[0] & 0x40)
        return;
    if (p[1] && (c = thing_out_of_place(p[1])) != NONE)
        thing_home(c);
    r = p + 5;
    if (!r[0])
        return;
    k = target(r, &at);
    if (k == NONE) {
        if (g.walker ? g.walker < 12 : (r[0] & 0x7F) != 36) {
            r[0] ^= 0x80;
            r[1] += r[0] & 0x80 ? -1 : 1;
        } else {
            route_event(r);
        }
        return;
    }
    n = p[1] ? 6 : 2;
    half = k && !p[1];
    c = nearer(p + 2, half ? at[0] >> 1 : at[0], n);
    c += nearer(p + 3, half ? at[1] >> 1 : at[1], n);
    if (c != 2)
        return;
    if (k) {                                    /* through the door */
        --at;
        p[1] = *at >> 2;
        at += (*at & 3) < 2 ? 5 : -3;
        half = !p[1];
        p[2] = half ? at[0] >> 1 : at[0];
        p[3] = half ? at[1] >> 1 : at[1];
        p[4] = half ? at[2] >> 1 : at[2];
    }
    if (r[0] != NONE)
        r[1] += r[0] & 0x80 ? -1 : 1;
}
