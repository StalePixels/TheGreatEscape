#ifndef VIEW_H_
#define VIEW_H_
#include "../game.h"
#include "../mask.h"

/* The window on the map, in pixels, before and after the pass. */
extern u16 cam_x, cam_y;        /* of this picture */
extern u16 from_x, from_y, to_x, to_y;

void world_scene(void);         /* the whole window again */
void world_follow(void);        /* what the way of the window needs */
void world_room(void);
void world_scroll(void);
void world_forget(void);        /* nothing of the camp is drawn */
void figures_start(void);
void figures_list(u8 fresh);    /* who is in the window. fresh: nobody was there before */
void figures_make(u8 part);
void figures_send(void);
void lights_start(void);
void lights_pass(void);
void lights_make(u8 part);
void lights_clear(void);
u8 lit(s16 x, s16 y);           /* a light shines on this pixel of the window */

/* blit.asm: numbers for the loops, then the loops. */
extern const u8 *b_src;
extern u8 *b_dst;
extern u8 b_rows, b_shift, b_flip;
extern u16 b_width, b_skip, b_step;
extern const u8 *b_cover;
void cell_copy(void);           /* 8 x 8 from a tile of 32 pixels to Layer 2 */
void look_copy(void);           /* b_rows rows of 192 pixels through the table `look` */
void piece_copy(void);          /* b_rows rows of b_width, without CLEAR */
void cover_and(u8 *dst, const u8 *src) __z88dk_callee;     /* 8 bytes */
extern u8 wide_high;            /* the high byte of the address of the table of tile_cover */
void tile_cover(void);          /* a sprite of 16 x 16 without what b_cover hides */
extern u8 look_high;            /* the high byte of the address of the table */
#define CLEAR 227
#endif
