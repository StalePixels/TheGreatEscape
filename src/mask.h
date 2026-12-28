/* What is nearer than a person hides him: walls, huts, fences, furniture. */
#ifndef MASK_H
#define MASK_H
#include "game.h"

/* The page PAGE_MASKS. A place in a list: mask, low and high column, low and high row, x, y, height. */
typedef struct {
    u8 camp[58][8];
    u8 room[47][7];
    u8 shapes[111][8];          /* 1: nothing hides this pixel */
    u8 width[30];
    u16 from[30];               /* the tiles of a mask, as a place in the page */
    u8 tiles[1];
} masks_t;

/* The masks that hide someone at mask_x, mask_y, mask_h in columns x0 to x1 and rows y0 to y1. */
#define MASKS_MOST 6
typedef struct {
    u8 x0, x1, y0, y1, width;
    const u8 *tiles;            /* in MMU3 */
} near_t;
u8 masks_find(near_t *to, u8 x0, u8 x1, u8 y0, u8 y1);
/* From now on masks_find looks only at the masks of the camp that touch these cells. 0, 255, 0, 255: at all. */
void masks_window(u8 x0, u8 x1, u8 y0, u8 y1);
#endif
