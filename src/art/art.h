#ifndef ART_H
#define ART_H
#include "../game.h"

/* dst ^= v for each white pixel of n rows of 8 pixels. */
typedef struct {
    const u8 *src;
    u8 *dst;
    u8 rows, value;
    u16 step;                   /* from the end of a row to the next one */
} xor_t;
extern xor_t xo;
void xor_bytes(void);           /* a byte for a pixel */
void xor_nibbles(void);         /* 4 bits. value is v * 17 */
#endif
