/* What the player does: walk, take, drop and use things. And where he may be. */
#include <string.h>
#include "rules.h"

static u8 *thing(u8 n)
{
    return AT(AT_THINGS) + (u8)(7 * n);
}

/* --- things ------------------------------------------------------------------------------- */

/* The place of a thing on the screen, in cells. p is its height. */
static void thing_place(u8 *p, u8 room)
{
    u8 x = p[-2], y = p[-1], h = p[0];

    if (room) {
        p[1] = eighth_up((u16)(0x200 + y - x) << 1);
        p[2] = eighth_up(0x800 - x - y - h);
    } else {
        p[1] = (u8)(0x40 + y - x) << 1;
        p[2] = -x - y - h;
    }
}

static void thing_put(u8 n)
{
    u8 *p = thing(n);

    p[1] = g.room;
    if (g.room) {
        p[2] = hero.x;
        p[3] = hero.y;
        p[4] = 5;
    } else {
        p[2] = eighth_up(hero.x);
        p[3] = eighth_up(hero.y);
        p[4] = 0;
    }
    thing_place(p + 4, g.room);
}

/* Someone finds thing c: it goes back to where it was at the start.
 * c can have the thing's flags in it. The original then uses the wrong place in both
 * tables and writes over some routes. That is kept. */
void thing_home(u8 c)
{
    const u8 *from;
    u8 *p, n;

    if (c == NONE)
        return;
    say(16, c);
    morale_down(5);
    n = 2 * (c & 15) + c;
    from = tab.homes + n;
    p = thing(c);
    p[0] &= 0x7F;
    p[1] = from[0];
    p[2] = from[1];
    p[3] = from[2];
    p[4] = from[0] ? 5 : 0;
    thing_place(p + 4, from[0]);
}

/* A thing in this room that does not belong here, or NONE. Nobody minds a parcel. */
u8 thing_out_of_place(u8 room)
{
    const u8 *p = AT(AT_THINGS);
    u8 i, n;

    for (i = THINGS; i; --i, p += 7) {
        if ((p[1] & 0x3F) != room)
            continue;
        n = p[0] & 15;
        if (tab.homes[3 * n] != room && n != PARCEL)
            return n;
    }
    return NONE;
}

/* Marks the things that are in the window. */
void things_near(void)
{
    u8 *p = AT(AT_THINGS) + 1;
    u8 i, x, y, left = g.map_x - 2, up = g.map_y - 1;

    for (i = THINGS; i; --i, p += 7) {
        x = p[4];
        y = p[5];
        if ((*p & 0x3F) == g.room && x >= left && x <= (u8)(left + 25) && y >= up && y <= (u8)(up + 17))
            *p |= 0xC0;
        else
            *p &= 0x3F;
    }
}

static u8 *thing_here(void)
{
    u8 *p = AT(AT_THINGS);
    u8 i, r = g.room ? 6 : 1;

    for (i = THINGS; i; --i, p += 7)
        if (p[1] & 0x80 && (u8)(g.at_x - r) < p[2] && (u8)(g.at_x + r) >= p[2] &&
            (u8)(g.at_y - r) < p[3] && (u8)(g.at_y + r) >= p[3])
            return p;
    return 0;
}

static void take(void)
{
    u8 *p, *to;

    if (g.held[0] != NONE && g.held[1] != NONE)
        return;
    p = thing_here();
    if (!p)
        return;
    to = g.held;
    if (*to != NONE)
        ++to;
    *to = p[0] & 31;
    if (g.room) {
        room_set();
        light_choose();
    }
    if (!(p[0] & 0x80)) {
        p[0] |= 0x80;
        reward_small();
    }
    p[1] = p[5] = p[6] = 0;
    blip(BLIP_TAKE);
}

static void drop(void)
{
    u8 n = g.held[0];

    if (n == NONE)
        return;
    if (n == UNIFORM)
        hero.dress = PRISONER_PIC;
    g.held[0] = g.held[1];
    g.held[1] = NONE;
    blip(BLIP_DROP);
    light_choose();
    thing_put(n);
}

/* --- the use of a thing ------------------------------------------------------------------------ */

/* A lock near the hero, as its index in tab.locks, or NONE. */
static u8 lock_near(void)
{
    const u8 *d;
    u8 i, n, r;
    const u8 *p;

    if (!g.room) {
        for (i = 0; i < 5; ++i) {
            d = door_at(tab.locks[i] & 0x7F);
            if (door_near(d) == 1 || (r = door_near(d + 4)) == 1)
                return i;
        }
        return r == 2 ? 5 : NONE;
    }
    for (i = 2; i < 10; ++i) {
        n = tab.locks[i] & 0x7F;
        for (p = g.doors; *p != NONE; ++p)
            if ((*p & 0x7F) == n) {
                d = door_at(*p);
                if ((u8)(d[1] - 3) < (u8)g.x && (u8)(d[1] + 3) >= (u8)g.x && (u8)(d[2] - 3) < (u8)g.y && (u8)(d[2] + 3) >= (u8)g.y)
                    return i;
                break;
            }
    }
    return NONE;
}

static void use_key(u8 door)
{
    u8 i = lock_near();

    if (i == NONE)
        return;
    if ((tab.locks[i] & 0x7F) != door) {
        say(7, 0);
        return;
    }
    tab.locks[i] &= 0x7F;
    reward_big();
    say(6, 0);
}

static void use_lockpick(void)
{
    u8 i = lock_near();

    if (i == NONE)
        return;
    g.lock = i;
    g.busy_until = g.tick - 1;
    hero.mode = PICKS;
    say(10, 0);
}

static void cut(u8 facing)
{
    hero.facing = facing;
    hero.input = 0x80;
    hero.mode = CUTS;
    hero.h = 12;
    hero.dress = PRISONER_PIC;
    g.busy_until = g.tick + 96;
    say(11, 0);
}

/* He is at one of the seven wires: four along y, then three along x. */
static void use_snips(void)
{
    const u8 *w = tab.walls + 72;
    u8 i;

    for (i = 0; i < 4; ++i, w += 6)
        if (g.at_y < w[3] && g.at_y >= w[2]) {
            if (g.at_x == w[1]) {
                cut(4);
                return;
            }
            if ((u8)(g.at_x - 1) == w[1]) {
                cut(6);
                return;
            }
        }
    for (i = 0; i < 3; ++i, w += 6)
        if (g.at_x >= w[0] && g.at_x < w[1]) {
            if (g.at_y == w[2]) {
                cut(5);
                return;
            }
            if ((u8)(g.at_y - 1) == w[2]) {
                cut(7);
                return;
            }
        }
}

static void use_shovel(void)
{
    if (g.room != 50 || *AT(AT_RUBBLE_X) == 0xFF)
        return;
    *AT(AT_RUBBLE_X) = 0xFF;
    *AT(AT_RUBBLE) = 0;
    room_set();
    light_choose();
    reward_big();
}

static void use_papers(void)
{
    static u8 outside[3];
    u8 i;

    if (g.at_x < 105 || g.at_x >= 109 || g.at_y < 73 || g.at_y >= 75)
        return;
    if (hero.dress != GUARD_PIC)
        to_cell();
    reward_big();
    hero.room = 0;
    for (i = 0; i < 3; ++i)
        outside[i] = far_byte(AT_OUTSIDE + i);
    go_through(&hero, outside);
}

/* The first prisoner that is here comes for the bribe. The original takes a stove, too. */
static void use_bribe(void)
{
    actor_t *a;

    for (a = actors + 1; a < actors + 8; ++a)
        if (a->who != NONE && a->who >= 20) {
            g.bribed = a->who;
            a->mode = HUNTS;
            return;
        }
}

static void use_poison(void)
{
    if ((g.held[0] != FOOD && g.held[1] != FOOD) || *AT(FOOD_AT) & 0x20)
        return;
    *AT(FOOD_AT) |= 0x20;
    reward_big();
}

static void use_uniform(void)
{
    if (hero.dress == GUARD_PIC || g.room >= 29)
        return;
    hero.dress = GUARD_PIC;
    reward_big();
}

static void use_parcel(void)
{
    *AT(PARCEL_ROOM) = 0x3F;
    g.held[g.held[0] == PARCEL ? 0 : 1] = NONE;
    thing_put(g.gift);
    say(12, 0);
    reward_big();
}

static void use(u8 n)
{
    if (n == NONE)
        return;
    g.x = hero.x;
    g.y = hero.y;
    g.h = hero.h;
    switch (n) {
    case WIRESNIPS: use_snips(); break;
    case SHOVEL: use_shovel(); break;
    case LOCKPICK: use_lockpick(); break;
    case PAPERS: use_papers(); break;
    case BRIBE: use_bribe(); break;
    case UNIFORM: use_uniform(); break;
    case POISON: use_poison(); break;
    case RED_KEY: use_key(22); break;
    case YELLOW_KEY: use_key(13); break;
    case GREEN_KEY: use_key(14); break;
    case PARCEL: use_parcel();
    }
}

/* A prisoner has the bribe. All guards who are here look at him. */
void take_bribe(void)
{
    actor_t *a;
    u8 i;

    reward_big();
    me->mode = 0;
    next_target(&me->route);
    i = g.held[0] == BRIBE ? 0 : 1;
    if (g.held[i] != BRIBE)
        return;
    g.held[i] = NONE;
    *AT(AT_THINGS + 7 * BRIBE + 1) = 0x3F;
    for (a = actors + 1; a < actors + 8; ++a)
        if (a->who < 20)
            a->mode = SAW_BRIBE;
    say(17, 0);
    say(18, 0);
}

/* --- the player ------------------------------------------------------------------------------------ */

static void picks(void)
{
    if (g.busy_until != g.tick)
        return;
    tab.locks[g.lock] &= 0x7F;
    say(6, 0);
    hero.mode &= ~3;
}

static void cuts(void)
{
    static const u8 walk[4] = WALK_KEYS;
    u8 n = g.busy_until - g.tick;

    if (!n) {
        hero.facing = 0;                        /* a fault of the original: always up and left */
        hero.input = 0x80;
        hero.h = 24;
        hero.mode &= ~3;
    } else if (n < 4) {
        hero.input = walk[hero.facing & 3] | 0x80;
    }
}

static void hero_stands(void)
{
    if (g.in_bed) {
        hero.route = 44;
        hero.step = 1;
        hero.to_x = hero.to_y = 46;
        hero.x = hero.y = 46;
        hero.h = 24;
        *AT(AT_BED_HERO) = 9;
        g.in_bed = 0;
    } else {
        hero.route = 43;
        hero.step = 0;
        hero.x = 52;
        hero.y = 62;
        *AT(AT_BENCH_HERO) = 13;
        g.at_table = 0;
    }
    room_set();
}

void hero_input(void)
{
    u8 k;

    if (g.cell || g.broken)
        return;
    if (hero.mode & 3) {
        g.hands = 31;
        if ((hero.mode & 3) == PICKS)
            picks();
        else
            cuts();
        return;
    }
    k = stick();
    if (!k) {
        if (!g.hands)
            return;
        --g.hands;
    } else {
        g.hands = 31;
        if (g.in_bed || g.at_table)
            hero_stands();
        if (k >= 9) {
            if (k == 10)
                take();
            else if (k == 11)
                drop();
            else if (k == 12)
                use(g.held[0]);
            else if (k == 15)
                use(g.held[1]);
            k = 0x80;
        }
    }
    if (k != hero.input)
        hero.input = k | 0x80;
}

/* --- where he may be -------------------------------------------------------------------------------- */

/* at is x, y in units of the map. Area 0 is the field, 1 the huts, 2 the yard. */
u8 in_area(u8 n, const u8 *at)
{
    const u8 *b = tab.allowed + 49 + 4 * n;

    return at[0] >= b[0] && at[0] < b[1] && at[1] >= b[2] && at[1] < b[3];
}

/* n is an area, or 0x80 + a room. */
static u8 is_in(u8 n)
{
    return n & 0x80 ? (n & 0x7F) == g.room : !g.room && in_area(n, &g.at_x);
}

static u8 may_be_here(void)
{
    const u8 *p, *q;
    u8 i, n, back = hero.route & 0x80;

    if (hero.mode & 3)
        return 0;
    if (g.clock >= 100)
        return g.room == 2;
    if (g.cell)
        return 1;
    n = hero.step + (back ? 1 : 0);
    if (hero.route == NONE)
        return is_in((hero.step & 0xF8) == 8 ? 1 : 2);
    for (i = 7, p = tab.allowed; *p != (hero.route & 0x7F); p += 3)
        if (!--i)
            return 1;
    q = tab.allowed + (u16)((p[1] | p[2] << 8) - 0x9EE4);
    if (is_in(q[n]))
        return 1;
    /* He may be at another step of his route: he goes on from there. */
    if (back)
        ++q;
    for (i = 0; q[i] != NONE; ++i)
        if (is_in(q[i])) {
            hero_route(hero.route, i);
            return 1;
        }
    return 0;
}

void flag_check(void)
{
    u8 has, i;

    if (g.room) {
        g.at_x = hero.x;
        g.at_y = hero.y;
        g.at_h = hero.h;
    } else {
        g.at_x = eighth_up(hero.x);
        g.at_y = eighth_up(hero.y);
        g.at_h = eighth_up(hero.h);
        /* Past the edge of the map he is free. The original's first limit moves with his height. */
        if (hero.sx >= 0x6C8 + ((hero.h + 4) >> 2 & 1) || hero.sy > 0x448) {
            has = 0;
            for (i = 0; i < 2; ++i)
                has += g.held[i] == COMPASS ? 1 : g.held[i] == PAPERS ? 2 : g.held[i] == PURSE ? 4 : g.held[i] == UNIFORM ? 8 : 0;
            escape_text(has);
            if (has == 5 || has == 3 || has >= 8)
                rules_new();
            to_cell();
        }
    }
    if (may_be_here()) {
        if (g.red)
            g.bell = NONE;
        g.red = 0;
    } else if (!g.red) {
        hero.input = 0;
        g.red = NONE;
    }
}
