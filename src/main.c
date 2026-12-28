/* The start, the time, and the way from the menu through the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <string.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game.h"
#include "sound.h"

u8 arg[4];
piece_t pieces[54];
u8 rom_start[16];
static u8 vectors[32 + 31];
volatile u8 frames;
static u8 frames_seen, sixty;
u16 pictures_made, passes_made;         /* for the tests */
u8 frames_most;                         /* the most frames that a picture has taken */
u8 test_go[4] = { NONE };               /* a room and a place there, where a test puts the hero */

static void frame_interrupt(void)
{
    ++frames;
}

void wait_frames(u8 n)
{
    u8 was = frames;

    while ((u8)(frames - was) < n)
        ;
}

/* --- the original's memory -------------------------------------------------------------------- */

static orig_read_t parts[4] = {
    { 0, 13615, 30000, PAGE_FILE, 0 },          /* 0x5B00 */
    { 0, 43619, 5940, PAGE_FILE + 3, 5424 },    /* 0xD030 */
    { 0, 8991, 4604, PAGE_FILE + 4, 3172 },     /* 0xE764 */
    { 0, 49563, 384, PAGE_FILE + 4, 7776 }      /* 0xF960 */
};

u8 file_read(void)
{
    u8 i, r;

    for (i = 0; i < 4; ++i) {
        r = (u8)(u16)sp_far8_ptr(orig_read, parts + i, SPO_PAGE_DISK);
        if (r != SPO_OK)
            return r;
    }
    return SPO_OK;
}

void block_in(void)
{
    ZXN_NEXTREG(REG_MMU0, PAGE_FILE);
    ZXN_NEXTREGA(REG_MMU1, PAGE_FILE + 1);
}

u8 far_byte(u16 a)
{
    a -= 0x5B00;
    ZXN_NEXTREGA(REG_MMU3, PAGE_FILE + (u8)(a >> 13));
    return WIN3[a & 0x1FFF];
}

/* --- what the rules need ------------------------------------------------------------------------- */

/* The five keys of a half row, 1 when they are down. */
u8 keys_row(u8 n)
{
    return ~z80_inp((u16)(u8)~(1 << n) << 8 | 0xFE) & 31;
}

u8 stick(void)
{
    return (u8)(u16)sp_far16((sp_far16_fn_t)menu_stick, SP_BANK16(BANK_MENU));
}

static void rows_free(void)
{
    while (keys_row(0) | keys_row(7))
        ;
}

u8 wants_to_stop(void)
{
    if (!(keys_row(0) & 1) || !(keys_row(7) & 1))
        return 0;
    sp_far16((sp_far16_fn_t)view_hide, SP_BANK16(BANK_VIEW));
    rows_free();
    sp_far16((sp_far16_fn_t)menu_stop_ask, SP_BANK16(BANK_MENU));
    return arg[0] ? 1 : 2;
}

void escape_text(u8 has)
{
    sp_far16((sp_far16_fn_t)view_hide, SP_BANK16(BANK_VIEW));
    arg[0] = has;
    sp_far16((sp_far16_fn_t)menu_escape, SP_BANK16(BANK_MENU));
}

/* --- time --------------------------------------------------------------------------------------------
 *
 * The original has no clock: a pass takes as long as its work. These are its T-states at
 * 3.5 MHz, in 256s. docs/map.md has them. A frame at 50 Hz has 69888. */
#define T(n) ((u16)((n) / 256UL))
#define T_OUTDOORS  T(100000)
#define T_ROOM      T(140000)
#define T_SHOWN     T(52000)
#define T_NEAR      T(15000)
#define T_BETWEEN   T(127000)
#define T_MOVED     T(82000)
#define T_BELL      T(32000)
#define T_FRAME     T(69888)

static s16 debt;                /* what the pass still has to last. It keeps the rest */
static u8 paid;                 /* the frames that are taken from it */
static u16 length;
static u8 was_x, was_y, was_part;

static void time_of_pass(void)
{
    const actor_t *a;
    u8 i, x, y;
    u16 t = g.room ? T_ROOM : T_OUTDOORS;

    for (i = 0, a = actors; i < 8; ++i, ++a) {
        if (a->mode == NONE)
            continue;
        x = (u8)(a->sx >> 3) - g.map_x + 3;
        y = (u8)(a->sy >> 3) - g.map_y + 4;
        t += x < 27 && y < 21 ? T_SHOWN : T_NEAR;
    }
    if (!g.room) {
        if (g.part_shown & 1)
            t += T_BETWEEN;
        if (g.map_x != was_x || g.map_y != was_y || g.part != was_part)
            t += T_MOVED;
    }
    was_x = g.map_x;
    was_y = g.map_y;
    was_part = g.part;
    for (i = 0; i < show.blip_count; ++i)
        t += T_BELL;
    length = t;
    debt += t;
}

/* One picture: puts it together, waits for the next frame, and shows it below the window. */
static void picture(void)
{
    u16 line;
    u8 n;

    sp_far16((sp_far16_fn_t)view_frame, SP_BANK16(BANK_VIEW));
    while (frames == frames_seen)
        ;
    n = frames - frames_seen;
    if (n > frames_most)
        frames_most = n;
    frames_seen = frames;
    do {
        line = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
        line |= (u16)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8;
    } while (line < VIEW_Y + VIEW_H || line > 240);
    sp_far16((sp_far16_fn_t)view_send, SP_BANK16(BANK_VIEW));
    ++pictures_made;
}

/* Pictures until the pass is over. The panel comes after the first one, and the rules start
 * for the next pass right after the last one: then no frame has all of the work. */
static void pass_shown(void)
{
    u16 step = sixty ? T_FRAME * 5 / 6 : T_FRAME;
    u8 n, sent = 0, panel = 0;

    for (;;) {
        n = frames - paid;
        paid += n;
        while (n--)
            debt -= step;
        if (debt <= 0)
            break;
        arg[0] = (u16)debt >= length ? 0 : 16 - (u8)(((uint32_t)(u16)debt << 4) / length);
        if (sent < show.blip_count)
            blip_play(show.blips[sent++]);
        picture();
        if (!panel) {
            panel = 1;
            sp_far16((sp_far16_fn_t)panel_pass, SP_BANK16(BANK_MENU));
        }
        if (debt <= (s16)step)
            break;
    }
    if (!panel)
        sp_far16((sp_far16_fn_t)panel_pass, SP_BANK16(BANK_MENU));
    if (debt < -(s16)(2 * T_FRAME))     /* it cannot catch up with more */
        debt = 0;
}

static void time_new(void)
{
    debt = 0;
    paid = frames_seen = frames;
    was_x = g.map_x;
    was_y = g.map_y;
    was_part = g.part;
}

/* --- the menu ------------------------------------------------------------------------------------------- */

static void menu(void)
{
    u16 t = 0, step = sixty ? T_FRAME * 5 / 6 : T_FRAME;

    arg[0] = 1;
    sp_far16((sp_far16_fn_t)view_backdrop, SP_BANK16(BANK_VIEW));
    tune_start();
    for (;;) {
        sp_far16((sp_far16_fn_t)menu_run, SP_BANK16(BANK_MENU));
        if (arg[0])
            break;
        wait_frames(1);
        arg[0] = 0;
        sp_far16((sp_far16_fn_t)view_backdrop, SP_BANK16(BANK_VIEW));
        t += step;
        if (t < T(300000))              /* a step of the tune */
            continue;
        t -= T(300000);
        tune_step();
        if (!(++g.tick & 1) && g.morale_shown < g.morale)
            ++g.morale_shown;
        sp_far16((sp_far16_fn_t)panel_pass, SP_BANK16(BANK_MENU));
    }
    tune_stop();
}

int main(void)
{
    u16 *vector;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);  /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    memcpy(rom_start, (const void *)0, sizeof rom_start);
    sp_far16((sp_far16_fn_t)art_load, SP_BANK16(BANK_ART));
    if (arg[0] != SPO_OK)
        for (;;)                        /* the card went away after the start-up */
            z80_outp(0xFE, 2);
    sixty = sp_video_is_60hz();
    sp_far16((sp_far16_fn_t)view_start, SP_BANK16(BANK_VIEW));
    vector = (u16 *)(((u16)vectors + 31) & 0xFFE0);
    sp_irq_im2_on(vector, frame_interrupt);
    vector[0] = (u16)sound_end;
    sound_start(sixty);
    sp_far16((sp_far16_fn_t)rules_start, SP_BANK16(BANK_RULES));
    sp_far16((sp_far16_fn_t)menu_start, SP_BANK16(BANK_MENU));
    menu();
    show.scene = show.room = 0;
    sp_far16((sp_far16_fn_t)rules_first, SP_BANK16(BANK_RULES));
    for (;;) {
        if (show.scene) {
            show.scene = show.room = 0;
            sp_far16((sp_far16_fn_t)panel_pass, SP_BANK16(BANK_MENU));
            sp_far16((sp_far16_fn_t)view_scene, SP_BANK16(BANK_VIEW));
            time_new();
        } else {
            if (show.room) {
                show.room = 0;
                sp_far16((sp_far16_fn_t)view_room, SP_BANK16(BANK_VIEW));
            }
            sp_far16((sp_far16_fn_t)view_pass, SP_BANK16(BANK_VIEW));
            time_of_pass();
            pass_shown();
        }
        sp_far16((sp_far16_fn_t)rules_pass, SP_BANK16(BANK_RULES));
        if (test_go[0] != NONE)
            sp_far16((sp_far16_fn_t)rules_test, SP_BANK16(BANK_RULES));
        ++passes_made;
    }
}
