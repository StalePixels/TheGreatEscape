#ifndef MENU_H_
#define MENU_H_
#include "../game.h"

const u8 *orig(u16 a);          /* the original's bytes from address a on, in MMU2 and MMU3 */
u8 *cell(u8 x, u8 y);           /* a cell of the panel, by the original's screen, in MMU3 */
void letters(const u8 *from, u16 at, u8 n, u8 colour);  /* at is a screen address of the original */
const u8 *text_at(const u8 *p, u8 colour);      /* address, count, letters. Returns what is after it */
void window_clear(void);
#endif
