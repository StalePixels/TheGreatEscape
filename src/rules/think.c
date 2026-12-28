/* What the people on the screen do next: they follow a route, or the hero. */
#include "rules.h"

static u8 span;                 /* how far the numbers of an aim are apart: 0, 2 or 3 bits */

/* All guards and dogs on the ground run after the hero. */
void hunt(void)
{
    actor_t *a;

    for (a = actors + 1; a < actors + 8; ++a)
        if (a->who < 20 && (u8)a->h < 32)
            a->mode = HUNTS;
}

/* A thing on the ground makes them run, but not the green key or the food. */
static void things_seen(void)
{
    const u8 *p;
    u8 i;

    if (g.room) {
        if (thing_out_of_place(g.room) != NONE)
            hunt();
        return;
    }
    p = AT(AT_THINGS) + 1;
    for (i = THINGS; i; --i, p += 7)
        if (*p & 0x80) {
            --p;                                /* a fault of the original: the rest is read one byte early */
            if ((*p & 15) != GREEN_KEY && (*p & 15) != FOOD) {
                hunt();
                return;
            }
        }
}

/* `me` looks for the hero. A uniform is good for all but the chief. */
static void suspects(void)
{
    u8 x, y, on;

    if (me->who && hero.dress == GUARD_PIC)
        return;
    if (me->mode == SAW_BRIBE)
        return;
    if (!g.room) {
        /* He sees along his way only, one unit to each side. */
        x = eighth_up(me->x);
        y = eighth_up(me->y);
        if (me->facing & 1) {
            if ((u8)(x - 1) >= g.at_x || (u8)(x + 1) < g.at_x)
                return;
            on = y < g.at_y;
        } else {
            if ((u8)(y - 1) >= g.at_y || (u8)(y + 1) < g.at_y)
                return;
            on = x < g.at_x;
        }
        if (me->facing & 2)
            on = !on;
        if (!on)
            return;
    }
    if (g.red) {
        g.bell = 0;
        hunt();
    } else if ((u8)me->h < 32) {
        me->mode = HASSLES;
    }
}

static u8 three;                /* the distance is 3. See behave */

/* Which key brings v to its aim. 0: it is there. */
static u8 aim(u16 v, u8 to, u8 less, u8 more)
{
    s16 d = v - ((u16)to << span);

    three = d == 3;
    if (d >= 3)
        return more;
    return d < -2 ? less : 0;
}

static u8 aim_x(void)
{
    u8 k = aim(me->x, me->to_x, 4, 8);

    if (!k)
        me->y_first = 1;
    return k;
}

static u8 aim_y(void)
{
    u8 k = aim(me->y, me->to_y, 7, 5);

    if (!k)
        me->y_first = 0;
    return k;
}

static void input_set(u8 k)
{
    if (k != me->input)
        me->input = k | 0x80;
}

/* `me` is where he wanted to be. */
static void arrives(void)
{
    u8 *r = &me->route;
    const u8 *d;
    u8 n;

    n = me->mode & 0x3F;
    if (n == HUNTS) {
        if (g.bribed == me->who)
            take_bribe();
        else
            to_cell();
        return;
    }
    if (n == HASSLES || n == SAW_BRIBE)
        return;
    if (n) {                                    /* a dog eats. Poison is quicker */
        g.food_time = *AT(FOOD_AT) & 0x20 ? 0xFF : 32;
        if (!three)
            me->route = 0;
        input_set(0);
        return;
    }
    if (three)
        return;
    if (me->mode & TO_DOOR) {
        n = route_byte(r[0], r[1]) ^ (r[0] & 0x80);
        r[1] += r[0] & 0x80 ? -1 : 1;
        d = door_at(n);
        me->room = *d >> 2;
        d += (*d & 3) < 2 ? 5 : -3;
        if (me == &hero) {
            hero.mode &= ~TO_DOOR;
            next_target(r);
        }
        go_through(me, d);
        blip(BLIP_DOOR);
        return;
    }
    if (r[0] != NONE)
        r[1] += r[0] & 0x80 ? -1 : 1;
    next_target(r);
}

void behave(void)
{
    actor_t *a;
    u8 k, first;

    if (me->wait) {
        --me->wait;
        return;
    }
    switch (me->mode) {
    case HASSLES:
        if (!g.hands) {
            me->mode = 0;
            next_target(&me->route);
            return;
        }
        /* fall through */
    case HUNTS:
        me->to_x = g.at_x;
        me->to_y = g.at_y;
        break;
    case TO_FOOD:
        if (!(*AT(FOOD_AT + 1) & 0x80)) {
            me->mode = 0;
            me->route = NONE;
            me->step = 0;
            next_target(&me->mode);             /* a fault of the original: the route is one byte on */
            return;
        }
        me->to_x = *AT(FOOD_AT + 2);
        me->to_y = *AT(FOOD_AT + 3);
        break;
    case SAW_BRIBE:
        for (a = actors + 1; a < actors + 8 && (g.bribed == NONE || a->who != g.bribed); ++a)
            ;
        if (a == actors + 8) {
            me->mode = 0;
            next_target(&me->route);
            return;
        }
        me->to_x = g.room ? a->x : eighth_up(a->x);
        me->to_y = g.room ? a->y : eighth_up(a->y);
        break;
    default:
        if (!me->route) {
            input_set(0);
            return;
        }
    }
    span = g.room ? 0 : me->mode & TO_DOOR ? 2 : 3;
    /* A fault of the original: a distance of 3 counts as none, but the key for the other
     * axis then comes from the wrong memory and is always the same. When it is the second
     * axis, he is there, and nothing of his route changes. */
    first = me->y_first;
    k = first ? aim_y() : aim_x();
    if (three) {
        input_set(first ? 8 : 7);
        return;
    }
    if (!k) {
        k = first ? aim_x() : aim_y();
        if (three)
            k = 0;
    }
    if (k)
        input_set(k);
    else
        arrives();
}

void all_behave(void)
{
    u8 i;

    g.off_screen = NONE;
    if (!g.bell)
        hunt();
    if (g.food_time && !--g.food_time) {
        *AT(FOOD_AT) &= ~0x20;
        thing_home(FOOD);
    }
    for (i = 1; i < 8; ++i) {
        me = actors + i;
        if (me->mode == NONE)
            continue;
        if (me->who < 20) {
            things_seen();
            if (g.red || g.hands)
                suspects();
            if (me->who >= 16 && *AT(FOOD_AT + 1) & 0x80)
                me->mode = TO_FOOD;
        }
        behave();
    }
    if (g.red || (!g.cell && g.hands))
        return;
    me = &hero;
    behave();
}
