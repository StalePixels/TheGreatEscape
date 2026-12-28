/* Plays the moves of the step `replay` of stage.lua with the rules on the computer, and
 * compares the state with the lines that the Next has logged: replay MEMORY LOG
 * Build it with -fpack-struct=1, so that the structures are as on the Next. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

u8 rom_start[16], test_go[4], block[65536], mask_x, mask_y, mask_h;
static unsigned pass;
static const u8 moves[] = { 1, 1, 9, 8, 0, 4, 6, 2, 10, 24, 1, 5, 0, 8, 2, 20, 4, 4, 9, 18, 8, 0, 0, 17 };

u8 far_byte(u16 a) { return block[a]; }
u8 wants_to_stop(void) { return 0; }
void escape_text(u8 has) { }
u8 stick(void)
{
    u8 v = moves[pass / 9 % sizeof moves];
    return (v & 2 ? 3 : v & 1 ? 6 : 0) + (v & 8 ? 1 : v & 4 ? 2 : 0) + (v & 16 ? 9 : 0);
}
#define WORDAT(a) (block[a] | block[(a) + 1] << 8)
#include "../rules/mask.h"

static u8 theirs[2000];
static int diff(const char *what, const void *mine, const u8 *next, int n, int size)
{
    int i, bad = 0;
    for (i = 0; i < n; ++i) if (((const u8 *)mine)[i] != next[i]) { printf("pass %u: %s %d+%d is %02x on the Next, %02x here\n", pass, what, i / size, i % size, next[i], ((const u8 *)mine)[i]); bad = 1; }
    return bad;
}
int main(int c, char **v)
{
    static char line[8000]; static u8 mem[65536]; FILE *f = fopen(v[1], "rb"), *log = fopen(v[2], "r"); const part_t *p; u8 *to = (u8 *)&tab; int n, i, bad = 0, seen = 0; char *s;
    if (!f || !log || fread(mem, 1, 65536, f) != 65536) return 2;
    if (sizeof(actor_t) != 28 || sizeof(game_t) != 51) { printf("actor_t has %d bytes, game_t %d: change stage.lua\n", (int)sizeof(actor_t), (int)sizeof(game_t)); return 2; }
    memcpy(block, mem, 65536);
    for (p = tab_parts; p->size; ++p) { memcpy(to, mem + p->from, p->size); to += p->size; }
    while (fgets(line, sizeof line, log)) {
        s = strstr(line, "replay "); if (!s) continue;
        n = strtol(s + 7, &s, 10);
        for (i = 0; *s && i < 2000; ) { unsigned x; if (*s == ' ') { ++s; continue; } if (sscanf(s, "%2x", &x) != 1) break; theirs[i++] = x; s += 2; }
        if (!seen) { rules_start(); g.tick = theirs[224 + 21] - 1; g.morale_shown = theirs[224 + 30]; rules_first(); g.morale_shown = theirs[224 + 30] - (g.tick & 1 && g.morale_shown < 112); }
        for (; pass < (unsigned)n; ++pass) rules_pass();
        ++seen;
        bad = diff("actor", actors, theirs, 224, 28) | diff("g", &g, theirs + 224, 51, 51) | diff("people and things", block + 0x7612, theirs + 275, 294, 7) | diff("text", &text, theirs + 569, 39, 39);
        if (bad) return 1;
    }
    printf("the same in %d places, %u passes\n", seen, pass);
    return !seen;
}
