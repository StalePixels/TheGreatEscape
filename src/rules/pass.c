/* The main loop of the original, the text line, score and morale, and the change of place. */
#include <string.h>
#include <setjmp.h>
#include "rules.h"

static jmp_buf top;

void restart(void)
{
    longjmp(top, 1);
}

/* A byte of the original's memory. 0x0000 is the Spectrum's ROM: route 0 is there. A route
 * can be anywhere after thing_home has written over it. */
u8 peek(u16 a)
{
    if (a >= 0x5B00 && a < 0x9B00)
        return *AT(a);
    if (a >= 0x9B00 && a < 0xFAE0)
        return far_byte(a);
    return a < 16 ? rom_start[a] : 0;
}

void blip(u8 n)
{
    if (show.blip_count < 8)
        show.blips[show.blip_count++] = n;
}

/* A letter of a text. Three of the texts are above 0xF000. */
#define LATE_TEXTS 0xF026
static u8 letter(u16 a)
{
    return a >= LATE_TEXTS ? tab.texts[a - LATE_TEXTS] : *AT(a);
}

/* --- the text line ------------------------------------------------------------------ */

/* c is a second number, which no text uses. It decides if a text comes twice. */
void say(u8 n, u8 c)
{
    u8 *p = text.list[text.count];

    if (p[0] == NONE)
        return;
    if (p[-2] == n && p[-1] == c)
        return;
    p[0] = n;
    p[1] = c;
    ++text.count;
}

void text_step(void)
{
    if (text.wait) {
        --text.wait;
        return;
    }
    if (text.at == 0x80) {
        if (text.count == 1)
            return;
        text.from = 0x7DCD + 2 * text.list[1][0];
        text.from = *AT(text.from) | *AT(text.from + 1) << 8;
        memmove(text.list[0], text.list[1], 16);
        --text.count;
        text.at = 0;
    } else if (text.at > 0x80) {
        --text.at;
        line[text.at & 31] = 0x23;
    } else {
        line[text.at & 31] = letter(text.from++);
        text.at = (text.at + 1) & 31;
        if (letter(text.from) == NONE) {
            text.wait = 31;
            text.at |= 0x80;
        }
    }
}

/* --- score and morale ------------------------------------------------------------------ */

void score_add(u8 n)
{
    u8 i;

    do {
        i = 5;
        do {
            --i;
            if (++g.score[i] != 10)
                break;
            g.score[i] = 0;
        } while (i);
    } while (--n);
}

static void morale_up(u8 n)
{
    g.morale += n;
    if (g.morale > 112)
        g.morale = 112;
}

void morale_down(u8 n)
{
    g.morale = g.morale > n ? g.morale - n : 0;
}

void reward_big(void)
{
    morale_up(10);
    score_add(50);
}

void reward_small(void)
{
    morale_up(5);
    score_add(5);
}

/* --- places ------------------------------------------------------------------------------ */

u8 eighth(u16 v)
{
    return v >> 3;
}

u8 eighth_up(u16 v)
{
    return (u16)(v + 4) >> 3;
}

void place(actor_t *a, u16 x, u16 y, u16 h)
{
    a->sx = (u16)(0x200 + y - x) << 1;
    a->sy = 0x800 - x - y - h;
}

u8 *door_at(u8 n)
{
    u8 *p = AT(AT_DOORS) + ((u16)(n & 0x7F) << 3);

    return n & 0x80 ? p + 4 : p;
}

/* The doors of this room. A door is two halves, one for each side. */
static void doors_find(void)
{
    const u8 *d = AT(AT_DOORS);
    u8 *to = g.doors;
    u8 i, room = g.room << 2;

    memset(to, NONE, 5);
    for (i = 0; i < 124; ++i, d += 4)
        if ((*d & 0xFC) == room)
            *to++ = i >> 1 | (i & 1 ? 0 : 0x80);
}

void room_set(void)
{
    doors_find();
    show.dark = 0;
    show.room = 1;
}

/* The colour of the window, and a tunnel without a torch is dark. */
void light_choose(void)
{
    if (g.room < 29) {
        show.light = !g.night ? 7 : g.room ? 5 : 0x41;
    } else if (g.held[0] == TORCH || g.held[1] == TORCH) {
        show.light = 2;
    } else {
        show.light = 1;
        show.dark = 1;
        show.room = 1;
    }
}

/* A stove or the crate is the second one on the screen. */
static void movable_set(u8 who, u8 n, u8 dress)
{
    const u8 *p = AT(AT_MOVABLE) + 9 * n;
    actor_t *a = actors + 1;

    a->who = who;
    a->mode = 0;
    a->route = a->step = a->to_x = a->to_y = 0;
    a->wait = a->y_first = a->stuck = 0;
    a->move = 0xCF76;
    a->frame = a->input = a->facing = 0;
    a->x = p[0] | p[1] << 8;
    a->y = p[2] | p[3] << 8;
    a->h = p[4] | p[5] << 8;
    a->dress = dress;
    a->pose = 0;
    a->room = g.room;
    place_again(a);
}

/* All who are here, in a place that he comes to. */
static void people_set(void)
{
    u8 i;

    for (i = 1; i < 8; ++i)
        person_leaves(actors + i);
    if (g.room == 2)
        movable_set(26, 0, STOVE_PIC);
    else if (g.room == 4)
        movable_set(27, 2, STOVE_PIC);
    else if (g.room == 9)
        movable_set(28, 1, CRATE_PIC);
    people_near();
    things_near();
    all_move();
    map_follow();
    hide_check();
}

void room_enter(void)
{
    g.part_shown = 0;
    room_set();
    g.map_x = 0x74;
    g.map_y = 0xEA;
    hero.input = 0x80;
    if (g.room >= 29) {
        hero.facing |= 4;
        hero.dress = PRISONER_PIC;      /* a uniform is gone after a tunnel, as in the original */
    } else {
        hero.facing &= ~4;
    }
    place_again(&hero);
    people_set();
    show.scene = 1;
    light_choose();
    score_add(1);
    restart();
}

void outdoors(void)
{
    place_again(&hero);
    g.map_x = eighth(hero.sx) - 11;
    g.map_y = eighth(hero.sy) - 6;
    g.room = 0;
    show.dark = 0;
    people_set();
    show.scene = 1;
    light_choose();
}

/* a goes to another place: to is x, y and height there. */
void go_through(actor_t *a, const u8 *to)
{
    if (a->room) {
        a->x = to[0];
        a->y = to[1];
        a->h = to[2];
    } else {
        a->x = (u16)to[0] << 2;
        a->y = (u16)to[1] << 2;
        a->h = (u16)to[2] << 2;
    }
    if (a != &hero) {
        person_leaves(a);
        return;
    }
    hero.mode &= ~BUSY;
    g.room = hero.room;
    if (g.room)
        room_enter();
    hero.input = 0x80;
    hero.facing &= 3;
    outdoors();
    restart();
}

/* --- the loop ----------------------------------------------------------------------------- */

static void bell_step(void)
{
    if (g.bell == NONE)
        return;
    if (g.bell && !--g.bell) {
        g.bell = NONE;
        return;
    }
    g.bell_lit = !g.bell_lit;
    if (g.bell_lit)
        blip(BLIP_BELL);
}

static void morale_check(void)
{
    if (g.morale >= 2)
        return;
    say(15, 0);
    g.broken = NONE;
    g.hands = 0;
}

static void one(void)
{
    morale_check();
    switch (wants_to_stop()) {
    case 1:
        rules_new();
        return;
    case 2:
        if (g.room)
            room_enter();
        outdoors();
    }
    text_step();
    hero_input();
    flag_check();
    walk_far();
    all_behave();
    people_far();
    people_near();
    things_near();
    bell_step();
    all_move();
    map_follow();
    text_step();
    bell_step();
    hide_check();
    bell_step();
    if (g.night)
        lights_step();
    if (!(++g.tick & 1)) {
        if (g.morale_shown < g.morale)
            ++g.morale_shown;
        else if (g.morale_shown > g.morale)
            --g.morale_shown;
    }
    if (!(g.tick & 63))
        event_step();
}

/* Runs f, which can give up the pass. */
void rules_do(void (*f)(void))
{
    show.blip_count = 0;
    if (!setjmp(top))
        f();
}

void rules_pass(void)
{
    rules_do(one);
}

/* --- the start ------------------------------------------------------------------------------ */

void rules_start(void)
{
    u8 i;
    actor_t *a;

    memset(&g, 0, sizeof g);
    memset(actors, 0, sizeof actors);
    memset(line, 0x23, sizeof line);
    for (i = 0, a = actors; i < 8; ++i, ++a) {
        a->route = 44;
        a->step = 1;
        a->to_x = a->to_y = 46;
        a->move = 0xCF76;
        a->h = 24;
        a->dress = PRISONER_PIC;
        a->room = *AT(0x801C + ((u16)i << 5));
        if (i)
            a->who = a->mode = NONE;
    }
    g.bell = NONE;
    g.bribed = NONE;
    g.gift = NONE;
    g.morale = 112;
    g.clock = 7;
    g.in_bed = NONE;
    memset(&text, 0, sizeof text);
    text.list[0][0] = text.list[0][1] = NONE;
    text.list[9][0] = NONE;
    text.count = 1;
    text.at = 0x80;
}

void rules_first(void)
{
    rules_do(rules_new);
}

void rules_new(void)
{
    u8 i;

    for (i = 0; i < THINGS; ++i)
        thing_home(i);
    text.count = 1;
    new_day();
    hero.mode = 0;
    memset(g.score, 0, 5);
    g.at_table = g.red = g.hands = g.cell = g.broken = 0;
    g.morale = 112;
    g.held[0] = g.held[1] = NONE;
    hero.dress = PRISONER_PIC;
    g.room = 2;
    hero_sleeps();
    room_enter();
}

static void test(void)
{
    static u8 to[3];

    memcpy(to, test_go + 1, 3);
    hero.room = test_go[0];
    test_go[0] = NONE;
    if (g.in_bed || g.at_table)
        hero.route = 0;
    g.in_bed = g.at_table = 0;
    go_through(&hero, to);
}

/* A test puts the hero somewhere. */
void rules_test(void)
{
    rules_do(test);
}
