/* The pages of RAM, and what the banks call. docs/ and AGENTS.md have the whole plan. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "rules/rules.h"
#include "art/sizes.h"

/* --- pages of 8K ----------------------------------------------------------------------
 * 18 to 23 Layer 2, 48 to 52 the original from 0x5B00 to 0xFADF, 96 and up as sizes.h says. */
#define PAGE_L2     18
#define PAGE_FILE   48

#define BANK_RULES  16
#define BANK_VIEW   17
#define BANK_ART    18
#define BANK_MENU   19

/* Windows for the CPU: 0x4000 is MMU2, 0x6000 is MMU3. A bank is at 0xC000. */
#define WIN2 ((u8 *)0x4000)
#define WIN3 ((u8 *)0x6000)
#define PAGE_ULA    10                  /* the light is drawn here */
#define PAGE_TILES  11                  /* the map of the panel, then its tiles */
#define TILE_MAP    0x6000
#define TILE_DEFS   0x6A00

/* Tiles of the panel: the first PANEL_TILES come from art.bin. */
#define TILE_LETTER PANEL_TILES
#define TILE_FLAG   ((u8)(TILE_LETTER + 37))    /* 15 */
#define TILE_HELD   ((u8)(TILE_LETTER + 52))    /* 8 */
#define TILE_NONE   ((u8)(TILE_LETTER + 60))    /* shows the window */

/* Colour groups of the panel, for a cell of the map. */
enum { IN_WIRE = 0x00, IN_MEDAL = 0x10, IN_POLE = 0x20, IN_THING = 0x30, IN_WHITE = 0x40, IN_YELLOW = 0x50, IN_GREY = 0x60,
       IN_GREEN = 0x70, IN_RED = 0x80 };

/* The window on the screen of 256 x 192. */
#define VIEW_X 56
#define VIEW_Y 16
#define VIEW_W 184
#define VIEW_H 128

/* --- main memory --------------------------------------------------------------------------- */
extern volatile u8 frames;
extern u8 arg[4];
void wait_frames(u8 n);
void block_in(void);
u8 keys_row(u8 n);
void blip_play(u8 n);
void tune_start(void);
void tune_stop(void);
extern u16 pictures_made, passes_made;
u8 file_read(void);             /* the original's memory to PAGE_FILE. An SPO_ result */

/* The pictures of the objects of a room. page 0: an outline. */
typedef struct {
    u8 page;
    u16 at;
    u8 w, h;
} piece_t;
extern piece_t pieces[54];

/* --- bank art: once, at the start ------------------------------------------------------------ */
void art_load(void);            /* arg[0] is an SPO_ result */

/* --- bank view -------------------------------------------------------------------------------- */
void view_start(void);
void view_scene(void);          /* draws a new place behind the closed window, then opens it */
void view_room(void);           /* the room has changed */
void view_pass(void);           /* after a pass of the rules */
void view_frame(void);          /* puts the next picture together. arg[0]: 0 to 16, the part of the pass */
void view_send(void);           /* shows it. Call it while the beam is outside the window */
void view_hide(void);           /* no people */
void view_light(void);          /* the colours for show.light */
void view_backdrop(void);       /* the camp behind the menu. arg[0]: 1 the first time */

/* --- bank menu --------------------------------------------------------------------------------- */
void menu_start(void);          /* the panel */
void menu_run(void);            /* one turn. arg[0]: 1 when a game starts */
void menu_stop_ask(void);       /* arg[0]: 1 when he says yes */
void menu_escape(void);         /* arg[0]: what he has */
void panel_pass(void);          /* the panel after a pass */
void *menu_stick(void);         /* what the player does, as a number */
extern u8 keys_chosen[10];

#endif
