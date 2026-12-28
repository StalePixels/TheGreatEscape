/* The clock: what the camp does through a day. And the cell. */
#include <string.h>
#include "rules.h"

/* The events, in the order of the file's table. */
enum { DAWN, WAKE, PARCEL_COMES, ROLL_CALL, ROLL_CHECK, TO_BREAKFAST, BREAKFAST_ENDS, TO_YARD, FROM_YARD,
       ROLL_CALL_2, ROLL_CHECK_2, TO_BED, GUARDS_IN, NIGHT, GUARDS_OUT };

#define FROM_CLOCK 0x30         /* the second number of a text, see say() */

/* All ten who march: five on `route`, five on the next one. */
static void march(u8 route, u8 step)
{
    u8 i;

    for (i = 0; i < 10; ++i)
        person_route(tab.marchers[i], i < 5 ? route : route + 1, step);
}

static void rooms_of_prisoners(u8 a, u8 b)
{
    u8 *p = AT(AT_PEOPLE + 7 * 20 + 1);
    u8 i;

    for (i = 0; i < 6; ++i, p += 7)
        *p = i < 3 ? a : b;
}

static void beds_set(u8 what)
{
    const u8 *p = AT(AT_BEDS);
    u8 i;

    for (i = 6; i; --i, p += 2)
        *AT(p[0] | p[1] << 8) = what;
}

static void benches_empty(void)
{
    u8 i;

    for (i = 0; i < 3; ++i)
        *AT(AT_BENCH_23 + 3 * i) = 13;
    for (i = 0; i < 4; ++i)
        *AT(AT_BENCH_25 + 3 * i) = 13;
}

static void wake(void)
{
    if (g.in_bed)
        hero.x = hero.y = 46;
    g.in_bed = 0;
    hero_route(42, 0);
    rooms_of_prisoners(3, 5);
    march(5, 0);
    beds_set(9);
    *AT(AT_BED_HERO) = 9;
    if (g.room && g.room < 6)
        room_set();
}

static void breakfast_ends(void)
{
    if (g.at_table) {
        hero.x = 52;
        hero.y = 62;
    }
    g.at_table = 0;
    hero_route(16 | 0x80, 3);
    rooms_of_prisoners(25, 23);
    march(16 | 0x80, 3);
    benches_empty();
    if (g.room && g.room < 29)
        room_set();
}

static void parcel_comes(void)
{
    const u8 *n;
    u8 i;

    if ((*AT(PARCEL_ROOM) & 0x3F) != 0x3F)
        return;
    for (i = 4, n = tab.gifts; i; --i, ++n)
        if ((*AT(AT_THINGS + 1 + 7 * *n) & 0x3F) == 0x3F) {
            g.gift = *n;
            memcpy(AT(PARCEL_ROOM), tab.parcel, 6);
            say(9, 0);
            return;
        }
}

static void roll_call(void)
{
    u8 i;

    say(8, FROM_CLOCK);
    for (i = 0; i < 10; ++i)
        person_route(tab.marchers[i], 26 + i, 0);
    hero_route(45, 0);
}

static void roll_check(void)
{
    actor_t *a;

    if (g.at_x >= 0x72 && g.at_x < 0x7C && g.at_y >= 0x6A && g.at_y < 0x72) {
        for (a = actors; a < actors + 8; ++a) {
            a->input = 0x80;
            a->facing = 3;
        }
        return;
    }
    g.bell = 0;
    say(0, FROM_CLOCK);
    hunt();
}

static void guards(u8 route, u8 step)
{
    u8 i;

    for (i = 0; i < 4; ++i)
        person_route(12 + i, route + i, step);
}

void event_step(void)
{
    const u8 *p = tab.events;
    u8 n;

    if (++g.clock == 140)
        g.clock = 0;
    for (n = 0; *p != g.clock; p += 3)
        if (++n == 15)
            return;
    /* The bell rings for most of them. */
    if (n != DAWN && n != PARCEL_COMES && n != ROLL_CHECK && n != ROLL_CHECK_2 && n < GUARDS_IN)
        g.bell = 40;
    switch (n) {
    case DAWN:
        say(19, FROM_CLOCK);
        morale_down(25);
        g.night = 0;
        light_choose();
        break;
    case WAKE:
        say(1, FROM_CLOCK);
        wake();
        break;
    case PARCEL_COMES:
        parcel_comes();
        break;
    case ROLL_CALL:
    case ROLL_CALL_2:
        roll_call();
        break;
    case ROLL_CHECK:
    case ROLL_CHECK_2:
        roll_check();
        break;
    case TO_BREAKFAST:
        say(2, FROM_CLOCK);
        hero_route(16, 0);
        march(16, 0);
        break;
    case BREAKFAST_ENDS:
        breakfast_ends();
        break;
    case TO_YARD:
        say(3, FROM_CLOCK);
        tab.locks[0] = 0;
        tab.locks[1] = 1;
        hero_route(14, 0);
        march(14, 0);
        break;
    case FROM_YARD:
        hero_route(14 | 0x80, 4);
        march(14 | 0x80, 4);
        break;
    case TO_BED:
        tab.locks[0] = 0x80;
        tab.locks[1] = 0x81;
        say(4, FROM_CLOCK);
        hero_route(5 | 0x80, 2);
        march(5 | 0x80, 2);
        break;
    case GUARDS_IN:
        guards(38 | 0x80, 3);
        break;
    case NIGHT:
        if (!g.in_bed)
            hero_route(44, 1);
        g.night = NONE;
        light_choose();
        break;
    case GUARDS_OUT:
        guards(38, 0);
    }
}

/* The people, the clock, the locks and the rooms as they are on the first morning. */
void new_day(void)
{
    const u8 *p = tab.beds;
    u8 *to;
    u8 i;

    for (i = 1; i < 8; ++i)
        person_leaves(actors + i);
    g.clock = 7;
    g.night = 0;
    hero.mode = 0;
    *AT(AT_RUBBLE) = 20;
    *AT(AT_RUBBLE_X) = 52;
    for (i = 0; i < 9; ++i)
        tab.locks[i] |= 0x80;
    beds_set(23);
    benches_empty();
    to = AT(AT_PEOPLE + 7 * 12 + 1);
    for (i = 0; i < 10; ++i, to += 7) {
        if (i == 4)
            to = AT(AT_PEOPLE + 7 * 20 + 1);
        to[0] = *p++;
        to[1] = *p++;
        to[2] = *p++;
        to[3] = 18;
        to[4] = 0;
    }
}

/* They have him: he loses what he has and all that he left in the camp, and goes to the cell. */
void to_cell(void)
{
    const u8 *p;
    u8 i, n;

    g.bell = NONE;
    for (i = 0; i < 2; ++i) {
        n = g.held[i];
        g.held[i] = NONE;
        thing_home(n);
    }
    p = AT(AT_THINGS);
    for (i = THINGS; i; --i, p += 7)
        if (!(p[1] & 0x3F))
            for (n = 0; n < 3; ++n)
                if (in_area(n, p + 2)) {
                    thing_home(p[0]);
                    break;
                }
    hero.room = 24;
    g.door = 20;
    morale_down(35);
    new_day();
    memcpy(AT(AT_PEOPLE + 1), tab.chief, 6);
    say(13, 0);
    say(14, 0);
    say(19, 0);
    g.cell = NONE;
    g.hands = 0;
    hero.dress = PRISONER_PIC;
    hero.facing = 3;
    hero.route = 0;
    go_through(&hero, AT(AT_CELL));
}
