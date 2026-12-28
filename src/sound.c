/* The sounds of the speaker, on the AY. A sound of the original is a tone of some hundredths of
 * a second: here channel A plays it, and the interrupt of a video line ends it on time. The
 * tune of the menu has two voices, on channels A and B. */
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game.h"
#include "sound.h"

static u16 lines_most;                  /* video lines in a frame */

static void ay(u8 r, u8 v)
{
    z80_outp(0xFFFD, r);
    z80_outp(0xBFFD, v);
}

void sound_start(u8 sixty)
{
    lines_most = sixty ? 262 : 312;
    ay(7, 0x3C);                        /* tones on A and B */
    ay(8, 0);
    ay(9, 0);
    ay(10, 0);
}

/* A change of the original's speaker takes 16 * wait + 33 T-states. The AY counts 16 of them, and
 * a video line is 224: the period, and how many lines all changes take. */
typedef struct {
    u8 period, lines;
} blip_t;
static const blip_t blips[] = { { 50, 172 }, { 66, 226 }, { 50, 132 }, { 50, 114 }, { 66, 151 } };

void blip_play(u8 n)
{
    const blip_t *b = blips + n;
    u16 line;

    intrinsic_di();
    ay(0, b->period);
    ay(1, 0);
    ay(8, 12);
    line = ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L);
    line |= (u16)(ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_H) & 1) << 8;
    line += b->lines;
    if (line >= lines_most)
        line -= lines_most;
    ZXN_NEXTREGA(REG_LINE_INTERRUPT_VALUE_L, line);
    ZXN_NEXTREGA(REG_LINE_INTERRUPT_CONTROL, 2 | (line >> 8));
    ZXN_NEXTREG(0xC4, 3);
    intrinsic_ei();
}

/* --- the tune ------------------------------------------------------------------------------------ */

#define PAGE_TUNE 52                    /* PAGE_FILE + 4 */
#define HERE(a) (WIN3 + ((a) - 0x5B00 - 0x8000))
static const u16 voices[2] = { 0xF546, 0xF7C7 };
static u16 at[2];
static u8 loud[2];

void tune_start(void)
{
    at[0] = at[1] = 0;
    loud[0] = loud[1] = 0;
}

void tune_stop(void)
{
    ay(8, 0);
    ay(9, 0);
}

/* One step: a note for each voice. 0 has none, and the last one fades. */
void tune_step(void)
{
    u8 i, n;
    const u8 *p;
    u16 v;

    ZXN_NEXTREG(REG_MMU3, PAGE_TUNE);
    for (i = 0; i < 2; ++i) {
        ++at[i];
        n = HERE(voices[i])[at[i]];
        if (n == 0xFF) {
            at[i] = 0;
            n = HERE(voices[i])[0];
        }
        if (!n) {
            loud[i] = loud[i] > 3 ? loud[i] - 3 : 0;
        } else {
            p = HERE(0xFA48) + 2 * n;
            v = (p[0] | p[1] << 8) + 1;
            v += v << 1;
            ay(2 * i, v);
            ay(2 * i + 1, v >> 8);
            loud[i] = i ? 12 : 14;
        }
        ay(8 + i, loud[i]);
    }
}
