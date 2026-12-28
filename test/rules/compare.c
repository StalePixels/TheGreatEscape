/* Compares the rules of src/rules with the original, which MAME's Spectrum has run with
 * record.lua: compare MEMORY STATES ROM. STATES has the memory from 0x5B00 to 0xFFFF after each
 * pass. Both play the same moves. */
#include <stdio.h>
#include <string.h>
#include "../../src/rules/rules.h"

#define WORDAT(a) (block[a] | block[(a) + 1] << 8)
u8 rom_start[16], test_go[4], block[65536], mask_x, mask_y, mask_h;
static u8 M[65536];
static const u8 moves[] = { 1, 1, 9, 8, 0, 4, 6, 2, 10, 24, 1, 5, 0, 8, 2, 20, 4, 4, 9, 18, 8, 0, 0, 17 };
static unsigned rd16(unsigned a) { return M[a] | M[a + 1] << 8; }

u8 far_byte(u16 a) { return block[a]; }
u8 wants_to_stop(void) { return 0; }
void escape_text(u8 has) { }
#include "mask.h"

static int bad; static long pass;
static void same(const char *what, unsigned mine, unsigned theirs)
{
    if (mine == theirs) return;
    printf("  %s is %x, the original has %x\n", what, mine, theirs);
    bad = 1;
}
static void diff(void)
{
    int i; char s[60]; unsigned a;
    for (i = 0; i < 8; ++i) {
        u8 *o = M + 0x8000 + 32 * i; actor_t *t = actors + i;
#define F(name, mine, theirs) sprintf(s, "%d." name, i), same(s, mine, theirs)
        F("who", t->who, o[0]); F("mode", t->mode, o[1]); 
        if (t->who == NONE) { F("input", t->input, o[13]); F("facing", t->facing, o[14]); continue; }
        F("route", t->route, o[2]); F("step", t->step, o[3]);
        F("to_x", t->to_x, o[4]); F("to_y", t->to_y, o[5]); F("wait", t->wait, o[7] & 15); F("y_first", t->y_first, o[7] >> 5 & 1);
        F("stuck", t->stuck, o[7] >> 6 & 1); F("move", t->move, rd16(0x800A + 32 * i)); F("frame", t->frame, o[12]);
        F("input", t->input, o[13]); F("facing", t->facing, o[14]); F("x", t->x, rd16(0x800F + 32 * i)); F("y", t->y, rd16(0x8011 + 32 * i));
        F("h", t->h, rd16(0x8013 + 32 * i)); F("dress", 0xCE22 + 6 * t->dress, rd16(0x8015 + 32 * i)); F("pose", t->pose, o[23]);
        F("sx", t->sx, rd16(0x8018 + 32 * i)); F("sy", t->sy, rd16(0x801A + 32 * i)); F("room", t->room, o[28]);
    }
    same("room", g.room, M[0x68A0]); same("door", g.door, M[0x68A1]); same("map_x", g.map_x, M[0x81BB]); same("map_y", g.map_y, M[0x81BC]);
    same("part", g.part, M[0xA7C6]); same("part_shown", g.part_shown, "\0\1\2\3"[M[0xA7C7] / 0x30]);
    same("at_x", g.at_x, M[0x81B8]); same("at_y", g.at_y, M[0x81B9]); same("at_h", g.at_h, M[0x81BA]);
    same("held", g.held[0] << 8 | g.held[1], M[0x8215] << 8 | M[0x8216]);
    for (i = 0; i < 4 && g.room; ++i) { same("doors", g.doors[i], M[0x81D6 + i]); if (g.doors[i] == NONE) break; }
    for (i = 0; i < 5; ++i) same("score", g.score[i], M[0xA132 + i]);
    same("tick", g.tick, M[0xA12F]); same("bell", g.bell, M[0xA130]); same("at_table", g.at_table, M[0xA137]); same("red", g.red, M[0xA138]);
    same("hands", g.hands, M[0xA139]); same("cell", g.cell, M[0xA13A]); same("broken", g.broken, M[0xA13B]); same("morale", g.morale, M[0xA13C]);
    same("clock", g.clock, M[0xA13D]); same("in_bed", g.in_bed, M[0xA13F]); same("morale_shown", g.morale_shown, M[0xA140]);
    same("night", g.night, M[0xA146]); same("bribed", g.bribed, M[0xAF8E]); same("beam", g.beam, M[0x81BD]);
    if (g.beam == 31) { same("beam_x", g.beam_x, M[0xAE76]); same("beam_y", g.beam_y, M[0xAE77]); }
    same("walker", g.walker, M[0x8217]); same("food_time", g.food_time, M[0xC891]); same("chance", g.chance, M[0xC41A]);
    same("busy_until", g.busy_until, M[0xA145]); same("text.at", text.at, M[0x7D10]); same("text.wait", text.wait, M[0x7D0F]);
    same("text.count", text.count, (u8)(M[0x7D11] - 0xFC) / 2);
    for (i = 1; i < text.count; ++i) same("text", text.list[i][0], M[0x7CFC + 2 * i]);
    for (a = 0x69AE; a < 0x7AC9; ++a) if (!(a >= 0x69B4 && a < 0x6B79) && ((block[a] ^ M[a]) & (a >= 0x76C8 && a < 0x7738 && (a - 0x76C8) % 7 == 1 ? 0xBF : 0xFF))) { sprintf(s, "%04x", a); same(s, block[a], M[a]); }
    for (i = 0; i < 9; ++i) same("lock", tab.locks[i], M[0xF05D + i]);
    for (i = 0; i < 21; ++i) same("light", tab.lights[i], M[0xAD29 + i]);
}

u8 stick(void)
{
    u8 v = moves[pass / 9 % sizeof moves];
    return (v & 2 ? 3 : v & 1 ? 6 : 0) + (v & 8 ? 1 : v & 4 ? 2 : 0) + (v & 16 ? 9 : 0);
}

int main(int c, char **v)
{
    static u8 mem[65536]; FILE *f = fopen(v[1], "rb"), *s = fopen(v[2], "rb"), *r; const part_t *p; u8 *to = (u8 *)&tab;

    if (!f || !s || fread(mem, 1, 65536, f) != 65536) return 2;
    memcpy(block, mem, 65536);
    for (p = tab_parts; p->size; ++p) { memcpy(to, mem + p->from, p->size); to += p->size; }
    if ((r = fopen(v[3], "rb"))) fread(rom_start, 1, 16, r);
    rules_start();
    rules_first();
    for (pass = 0; !bad && fread(M + 0x5B00, 1, 0xA500, s) == 0xA500; ++pass) {
        rules_pass();
        diff();
    }
    printf("%s, %ld passes, clock %d\n", bad ? "DIFFERENT" : "the same", pass, g.clock);
    return bad || !pass;
}
