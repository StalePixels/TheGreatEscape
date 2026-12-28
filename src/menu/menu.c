/* The menu, the choice of keys, and the questions. All texts are in the player's file. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "menu.h"

static u8 chosen;               /* 0 keys, 1 Kempston, 2 Sinclair, 3 Protek */
u8 keys_chosen[10];             /* row and key of left, right, up, down, fire */

/* --- the devices ---------------------------------------------------------------------------- */

/* Up 1, down 2, left 3, right 6, fire 9, added. */
static u8 device(void)
{
    u8 v, k, i, l, r, u, d, f;

    switch (chosen) {
    case 1:
        v = z80_inp(0x1F);
        r = v & 1;
        l = v & 2;
        d = v & 4;
        u = v & 8;
        f = v & 16;
        break;
    case 2:                     /* 6 left, 7 right, 8 down, 9 up, 0 fire */
        v = keys_row(4);
        l = v & 16;
        r = v & 8;
        d = v & 4;
        u = v & 2;
        f = v & 1;
        break;
    case 3:                     /* 5 left, 8 right, 7 up, 6 down, 0 fire */
        v = keys_row(4);
        l = keys_row(3) & 16;
        r = v & 4;
        u = v & 8;
        d = v & 16;
        f = v & 1;
        break;
    default:
        k = 0;
        for (i = 0; i < 5; ++i) {
            k <<= 1;
            if (keys_row(keys_chosen[2 * i]) & keys_chosen[2 * i + 1])
                k |= 1;
        }
        l = k & 16;
        r = k & 8;
        u = k & 4;
        d = k & 2;
        f = k & 1;
        break;
    }
    return (l ? 3 : r ? 6 : 0) + (u ? 1 : d ? 2 : 0) + (f ? 9 : 0);
}

void *menu_stick(void)
{
    return (void *)(u16)device();
}

static u8 any_key(void)
{
    u8 i;

    for (i = 0; i < 8; ++i)
        if (keys_row(i))
            return 1;
    return z80_inp(0x1F) & 16;
}

/* Y is 1, N is 0. */
static u8 yes(void)
{
    text_at(orig(0xF014), IN_YELLOW);
    for (;;) {
        if (keys_row(5) & 16)
            return 1;
        if (keys_row(7) & 8)
            return 0;
    }
}

/* --- the choice of keys ------------------------------------------------------------------------- */

#define PROMPTS 0xF2AD          /* six texts */
#define ROWS    0xF2E2          /* the ports of the eight rows, in the order of the names */
#define NAMES   0xF2EB          /* of the long ones: length, letters */
#define GLYPHS  0xF303          /* five for each row. 0x80 + n: a name */
#define PLACES  0xF32B          /* where the name of each key goes */

static void keys_choose(void)
{
    const u8 *p;
    u8 i, n, row, bit, k, held;
    u16 at;

    do {
        window_clear();
        for (i = 0, at = PROMPTS; i < 6; ++i) {
            p = orig(at);
            at += 3 + p[2];
            text_at(p, i ? IN_WHITE : IN_YELLOW);
        }
        memset(keys_chosen, NONE, sizeof keys_chosen);
        held = 1;
        for (n = 0; n < 5; ) {
            wait_frames(1);
            k = 0;
            for (row = 0; row < 8; ++row) {
                bit = *orig(ROWS + row);
                for (i = 0; bit & 1; bit >>= 1)
                    ++i;
                /* i is the row of the keyboard */
                k = keys_row(i);
                if (k)
                    break;
            }
            if (!k) {
                held = 0;
                continue;
            }
            if (held)
                continue;
            held = 1;
            for (bit = 16; !(bit & k); bit >>= 1)
                ;
            for (k = 0; k < n && !(keys_chosen[2 * k] == i && keys_chosen[2 * k + 1] == bit); ++k)
                ;
            if (k < n)
                continue;               /* it has another use */
            keys_chosen[2 * n] = i;
            keys_chosen[2 * n + 1] = bit;
            at = GLYPHS + 5 * row;
            for (; !(bit & 1); bit >>= 1)
                ++at;
            p = orig(PLACES + 2 * n);
            k = *orig(at);
            {
                u16 to;

                p = orig(PLACES + 2 * n);
                to = p[0] | p[1] << 8;
                if (k & 0x80) {
                    p = orig(NAMES + (k & 0x7F));
                    letters(p + 1, to, p[0], IN_YELLOW);
                } else {
                    letters(orig(at), to, 1, IN_YELLOW);
                }
            }
            ++n;
        }
        wait_frames(16);
    } while (!yes());
    window_clear();
}

/* --- the menu ------------------------------------------------------------------------------------------ */

static void menu_texts(void)
{
    u16 at = 0xF446;
    const u8 *p;
    u8 i;

    for (i = 0; i < 8; ++i) {
        p = orig(at);
        at += 3 + p[2];
        text_at(p, i == 0 ? IN_YELLOW : i < 2 ? IN_WHITE : i < 6 ? (i - 2 == chosen ? IN_YELLOW : IN_WHITE) : IN_GREY);
    }
}

/* One turn of the menu. arg[0]: 1 when a game starts. */
void menu_run(void)
{
    static u8 drawn;
    u8 v = keys_row(3) & 15, i;

    arg[0] = 0;
    if (!drawn) {
        drawn = 1;
        menu_texts();
    }
    if (v) {
        for (i = 0; !(v & 1); v >>= 1)
            ++i;
        if (i != chosen) {
            chosen = i;
            menu_texts();
        }
    } else if (keys_row(4) & 1) {
        window_clear();
        drawn = 0;
        if (!chosen)
            keys_choose();
        arg[0] = 1;
    }
}

/* --- the questions ------------------------------------------------------------------------------------------ */

void menu_stop_ask(void)
{
    arg[0] = yes();
    window_clear();
}

/* How the escape ends: the texts of the original for what he has. */
void menu_escape(void)
{
    u8 has = arg[0];
    u16 at = 0xA5CE;
    u8 i;
    const u8 *p;

    for (i = 0; i < 3; ++i) {
        p = orig(at);
        at += 3 + p[2];
        text_at(p, IN_YELLOW);
    }
    if (has == 5 || has == 3) {
        p = text_at(orig(0xA5FD), IN_WHITE);
        at = 0xA5FD + 3 + *(orig(0xA5FD) + 2);
        text_at(orig(at), IN_WHITE);
    } else {
        text_at(orig(0xA628), IN_WHITE);
        text_at(orig(has >= 8 ? 0xA63E : !has ? 0xA652 : has & 1 ? 0xA676 : 0xA667), IN_WHITE);
    }
    text_at(orig(0xA68E), IN_GREY);
    while (any_key())
        ;
    while (!any_key())
        ;
    while (any_key())
        ;
    window_clear();
}
