/* The view: a new place, a pass, a picture. */
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "../nr.h"
#include "view.h"

static u8 fresh;
static u8 light_now;

/* The palette `select` from the tables. n entries of 2 bytes. */
static void palette(u8 select, u16 from, u16 n)
{
    const u8 *p = WIN3 + from;

    ZXN_NEXTREG(REG_MMU3, PAGE_TABLES);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, select);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (n <<= 1; n; --n)
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, *p++);
}

void view_light(void)
{
    if (show.light == light_now)
        return;
    light_now = show.light;
    palette(RPC_SELECT_LAYER_2_PALETTE_0, light_now == 7 ? TABLE_MOOD0 : light_now == 2 ? TABLE_MOOD3 : light_now == 5 ? TABLE_MOOD2 : TABLE_MOOD1, 256);
}

static void clip_layer2(u8 x0, u8 x1, u8 y0, u8 y1)
{
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 7);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, x0);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, x1);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, y0);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_LAYER_2, y1);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, x0);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, x1);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, y0);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_SPRITES, y1);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_ULA, x0);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_ULA, x1);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_ULA, y0);
    ZXN_NEXTREGA(REG_CLIP_WINDOW_ULA, y1);
}

static void closed(void)
{
    clip_layer2(255, 0, 191, 0);
}

void view_hide(void)
{
    closed();
}

/* The window opens from its middle, in the time that the original takes. */
static void opens(void)
{
    u8 i, x, y;

    for (i = 1; i <= 16; ++i) {
        x = (u16)(VIEW_W / 2) * i >> 4;
        y = (VIEW_H / 2 / 16) * i;
        wait_frames(1);
        clip_layer2(VIEW_X + VIEW_W / 2 - x, VIEW_X + VIEW_W / 2 - 1 + x, VIEW_Y + VIEW_H / 2 - y, VIEW_Y + VIEW_H / 2 - 1 + y);
    }
}

static void to_set(void)
{
    static const u8 part_x[4] = { 8, 4, 8, 4 };

    from_x = to_x;
    from_y = to_y;
    if (g.room) {
        to_x = 8;
        to_y = 0;
        from_x = to_x;
        from_y = to_y;
    } else {
        to_x = ((u16)g.map_x << 3) + part_x[g.part_shown];
        to_y = ((u16)g.map_y << 3) + (g.part_shown << 1);
    }
}

void view_start(void)
{
    u16 i;

    closed();
    ZXN_NEXTREG(NR_TILES_CONTROL, 0);
    /* the ULA screen has only light: ink adds, paper is black */
    ZXN_NEXTREG(REG_MMU2, PAGE_ULA);
    memset(WIN2, 0, 6144);
    memset(WIN2 + 6144, 7, 768);
    z80_outp(0xFE, 0);
    lights_start();
    figures_start();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_ULA_PALETTE_0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    for (i = 0; i < 256; ++i) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, i == 7 ? 0x6C : 0);          /* 3, 3, 1 */
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, i == 7 ? 1 : 0);
    }
    palette(RPC_SELECT_SPRITES_PALETTE_0, TABLE_SPRITES, 192);
    palette(TILEMAP_PALETTE, TABLE_PANEL, 256);
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0);
    light_now = 0;
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, 0xE3);
    ZXN_NEXTREG(NR_TILES_CLEAR, 3);
    ZXN_NEXTREG(NR_ULA_X, 0);
    ZXN_NEXTREG(NR_ULA_Y, 0);
    ZXN_NEXTREG(REG_LAYER_2_OFFSET_X, 0);
    ZXN_NEXTREG(NR_LAYER_2_X_HIGH, 0);
    ZXN_NEXTREG(NR_ULA_CONTROL, 0);                    /* the ULA is what is added */
    /* Layer 2 + ULA below the sprites, and the panel over them */
    ZXN_NEXTREGA(REG_SPRITE_LAYER_SYSTEM, RSLS_SPRITES_VISIBLE | (6 << 2));
    z80_outp(0x123B, 2);
    ZXN_NEXTREGA(NR_TILES_MAP, (TILE_MAP - 0x4000) >> 8);
    ZXN_NEXTREGA(NR_TILES_DEFS, (TILE_DEFS - 0x4000) >> 8);
    ZXN_NEXTREG(REG_CLIP_WINDOW_CONTROL, 8);
    ZXN_NEXTREG(NR_CLIP_TILES, 0);
    ZXN_NEXTREG(NR_CLIP_TILES, 159);
    ZXN_NEXTREG(NR_CLIP_TILES, 0);
    ZXN_NEXTREG(NR_CLIP_TILES, 255);
    ZXN_NEXTREG(NR_TILES_CONTROL, 0x80);
}

void view_frame(void)
{
    u8 part = arg[0];

    cam_x = from_x + (((s16)(to_x - from_x) * part) >> 4);
    cam_y = from_y + (((s16)(to_y - from_y) * part) >> 4);
    lights_make(part);
    figures_make(part);
}

void view_send(void)
{
    world_scroll();
    figures_send();
    view_light();
}

void view_pass(void)
{
    to_set();
    if (!g.room)
        world_follow();
    lights_pass();
    figures_list(fresh);
    fresh = 0;
}

void view_room(void)
{
    if (g.room)
        world_room();
}

void view_scene(void)
{
    closed();
    lights_clear();
    to_set();
    from_x = to_x;
    from_y = to_y;
    world_scene();
    lights_pass();
    figures_list(1);
    arg[0] = 16;
    view_frame();
    wait_frames(1);
    view_send();
    opens();
}

/* The camp at night, and the window goes over it. For the menu. */
void view_backdrop(void)
{
    static u16 at;
    u16 x;

    if (arg[0]) {
        closed();
        lights_clear();
        g.room = 0;
        show.light = 0x41;
        at = 300;
        world_forget();
    } else {
        world_scroll();                 /* the frame has just begun: the beam is above the window */
    }
    ++at;
    x = at % 2600;
    from_x = to_x = cam_x = x < 1300 ? 40 + x : 2640 - x;
    from_y = to_y = cam_y = 380 + (x < 1300 ? x >> 2 : (2600 - x) >> 2);
    world_follow();
    if (arg[0]) {
        world_scroll();
        view_light();
        opens();
    }
}
