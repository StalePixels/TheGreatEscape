/* Routes: where a person goes next, and what happens at the end.
 *
 * r points to a route and its step, of someone on the screen or in the list of all
 * people. g.off_screen tells which: a person's number, or NONE for `me`. */
#include "rules.h"

/* The next number, for a walk with no aim. */
static u8 chance(void)
{
    return *AT(AT_CHANCE | ++g.chance) & 15;
}

static u16 route_at(u8 n)
{
    const u8 *p = AT(AT_ROUTES) + (u8)(n << 1);

    return p[0] | p[1] << 8;
}

/* The number at a step of a route: a door, or a place + 40. */
u8 route_byte(u8 route, u8 step)
{
    return peek(route_at(route) + (step == NONE ? 0xFFFF : step));
}

/* 0: a place, 0x80: a door, NONE: the route is at its end. */
u8 target(u8 *r, u8 **at)
{
    u8 b;

    if (r[0] == NONE) {
        r[1] = (r[1] & 0xF8) + (chance() & 7);
        b = r[1];
    } else {
        b = route_byte(r[0], r[1]);
        if (b == NONE) {
            *at = r;
            return NONE;
        }
        if ((b & 0x7F) < 40) {
            *at = door_at(b ^ (r[0] & 0x80)) + 1;
            return 0x80;
        }
        b -= 40;
    }
    *at = AT(AT_PLACES) + (u8)(b << 1);
    return 0;
}

static void step_on(u8 *r)
{
    if (r[0] & 0x80)
        --r[1];
    else
        ++r[1];
}

static void turn_back(u8 *r)
{
    r[0] ^= 0x80;
    step_on(r);
}

/* The next aim of `me`. */
void next_target(u8 *r)
{
    u8 *at;
    u8 kind = target(r, &at);

    if (kind == NONE) {
        route_end(r);
        return;
    }
    if (kind)
        me->mode |= TO_DOOR;
    r[2] = at[0];
    r[3] = at[1];
}

void route_end(u8 *r)
{
    u8 who = me->who & 31;

    if (r != &hero.route) {
        if (who ? who < 12 : (r[0] & 0x7F) != 36) {
            turn_back(r);
            return;
        }
    }
    route_event(r);
    if (r[0])
        next_target(r);
}

static void route_put(u8 *r, u8 route, u8 step)
{
    r[0] = route;
    r[1] = step;
}

/* The start of a new route of a. */
static void route_begin(actor_t *a)
{
    u8 *r = &a->route, *at;
    u8 kind, x;

    g.off_screen = NONE;
    kind = target(r, &at);
    x = at[1];
    r[2] = at[0];
    r[3] = x;
    if (kind == NONE) {
        me = a;
        next_target(r);
    } else if (kind) {
        a->mode |= TO_DOOR;
    }
}

void hero_route_now(u8 route, u8 step)
{
    hero.mode &= ~TO_DOOR;
    route_put(&hero.route, route, step);
    route_begin(&hero);
}

void hero_route(u8 route, u8 step)
{
    if (!g.cell)
        hero_route_now(route, step);
}

void person_route(u8 who, u8 route, u8 step)
{
    u8 *p = AT(AT_PEOPLE) + 7 * who;
    actor_t *a;

    if (!(*p & 0x40)) {
        route_put(p + 5, route, step);
        return;
    }
    for (a = actors + 1; a < actors + 8; ++a)
        if (a->who == who) {
            a->mode &= ~TO_DOOR;
            route_put(&a->route, route, step);
            route_begin(a);
            return;
        }
}

/* --- the end of a route ------------------------------------------------------------- */

/* He is no longer a figure: he sits or lies in the picture of the room. */
static void settle(u8 *r, u8 room)
{
    r[0] = 0;
    if (g.room == room) {
        if (g.off_screen == NONE) {
            me->room = NONE;
        } else {
            /* A fault of the original: the byte that it changes belongs to another person. */
            u16 a = AT_PEOPLE + 7 * g.off_screen + 5;
            *AT((a & 0xFF00) | (u8)(a + 26)) = NONE;
        }
        room_set();
    } else if (g.off_screen != NONE) {
        r[-4] = NONE;
    }
}

static void sits(u8 *r)
{
    u8 n = r[0] - 18;

    if (n < 3)
        *AT(AT_BENCH_25 + 3 * n) = 5;
    else
        *AT(AT_BENCH_23 + 3 * (n - 3)) = 5;
    settle(r, n < 3 ? 25 : 23);
}

static void sleeps(u8 *r)
{
    u8 n = r[0] - 7;
    const u8 *p = AT(AT_BEDS) + 2 * n;

    *AT(p[0] | p[1] << 8) = 23;
    settle(r, n < 3 ? 3 : 5);
}

static void hero_settles(void)
{
    hero.route = 0;
    hero.x = hero.y = 0;
    place_again(&hero);
    room_set();
}

static void hero_sits(void)
{
    *AT(AT_BENCH_HERO) = 19;
    g.at_table = NONE;
    hero_settles();
}

void hero_sleeps(void)
{
    *AT(AT_BED_HERO) = 23;
    g.in_bed = NONE;
    hero_settles();
}

static u8 who_now(void)
{
    return g.off_screen == NONE ? me->who : g.off_screen;
}

static void to_bed(u8 *r)
{
    u8 who = who_now();

    if (!who && g.off_screen == NONE) {
        hero_route(44, 0);
        return;
    }
    r[1] = 0;
    if (who >= 20) {
        r[0] = who - 13;
    } else if (who & 1) {
        r[1] = 1;
        r[0] = 13 | 0x80;
    } else {
        r[0] = 13;
    }
}

static void to_table(u8 *r)
{
    u8 who = who_now();

    if (!who && g.off_screen == NONE) {
        hero_route(43, 0);
        return;
    }
    r[1] = 0;
    r[0] = who >= 20 ? who - 2 : 24 + (who & 1);
}

void route_event(u8 *r)
{
    static const u8 areas[3] = { 8, 16, 56 };
    const u8 *p;
    u8 i, n = r[0];

    if (n >= 7 && n < 13) {
        sleeps(r);
        return;
    }
    /* The sixth prisoner stands at breakfast: a fault of the original, which stops at 22. */
    if (n >= 18 && n < 23) {
        sits(r);
        return;
    }
    for (i = 24, p = tab.ends; *p != n; p += 2)
        if (!--i) {
            r[0] = 0;
            return;
        }
    switch (n = p[1]) {
    case 4:
        g.cell = 0;
        n = 0;
        /* fall through */
    case 0:
    case 1:
    case 2:
        route_put(r, NONE, areas[n]);
        break;
    case 3:
        to_bed(r);
        break;
    case 5:
        to_table(r);
        break;
    case 6:
        route_put(r, 3, 21);
        break;
    case 7:
        route_put(r, 5, 0);
        break;
    case 8:
        hero_sleeps();
        break;
    case 9:
        hero_sits();
        break;
    default:
        route_put(r, 36 | 0x80, 3);
        g.hands = 0;
        hero_route_now(37, 0);
    }
}
