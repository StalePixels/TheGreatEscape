/* The rules of the game. They change the state and never the screen.
 *
 * The tables of the player's file are read where the original has them. AT(a) is a
 * pointer to the byte at address a of the original, for a from 0x5B00 to 0x9AFF. The
 * people off the screen, the things and the rooms change there too, as in the original.
 * Tables above 0x9AFF are copied to `tab` once, at the start.
 *
 * docs/map.md has the rules, the tables and the names used here.
 */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef int8_t s8;
typedef int16_t s16;

#ifdef __SDCC
/* 16K of the file are in MMU0 and MMU1 while the rules run. */
#define AT(a)   ((u8 *)(u16)((u16)(a) - 0x5B00))
#else
extern u8 block[65536];
#define AT(a)   (block + (u16)(a))
#endif

#define NONE 0xFF

/* Addresses of the original. */
enum {
    AT_MOVABLE = 0x69AE,        /* stove, crate, stove: 9 bytes each, the place first */
    AT_BEDS = 0x6B79,           /* the addresses of the bed of each of six prisoners */
    AT_SIZES = 0x6B85,          /* the walls of a room: high x, low x, high y, low y */
    AT_ROOMS = 0x6BAD,          /* the address of each room, from room 1 */
    AT_BED_HERO = 0x6C61,
    AT_BENCH_23 = 0x6F17,
    AT_BENCH_25 = 0x6F4F,
    AT_BENCH_HERO = 0x6F58,
    AT_RUBBLE_X = 0x7077,
    AT_RUBBLE = 0x708C,
    AT_PEOPLE = 0x7612,         /* 26 of 7 bytes: who + 0x40 when on the screen, room, x, y, height, route, step */
    AT_THINGS = 0x76C8,         /* 16 of 7: thing + flags, room + flags, x, y, height, screen x, y */
    AT_ROUTES = 0x7738,         /* the address of each route */
    AT_PLACES = 0x783A,         /* x, y */
    AT_DOORS = 0x78D6,          /* 62 pairs of room * 4 + direction, x, y, height */
    AT_CELL = 0x7AC6
};
#define AT_OUTSIDE 0xEFF9       /* where he stands after the main gate: x, y, height */
#define AT_CHANCE 0x9000        /* too large for an enum of 16 bits */

enum { FOOD = 7, FOOD_AT = AT_THINGS + 7 * FOOD, PARCEL_ROOM = AT_THINGS + 7 * 12 + 1 };
enum { WIRESNIPS, SHOVEL, LOCKPICK, PAPERS, TORCH, BRIBE, UNIFORM, FOOD_, POISON, RED_KEY, YELLOW_KEY, GREEN_KEY,
       PARCEL, RADIO, PURSE, COMPASS, THINGS };

/* The tables above 0x9AFF, in one block. tab_parts in tables.c says which they are. */
typedef struct {
    u8 allowed[61];             /* 0x9EE4: route and address of its list, the lists, then three areas */
    u8 events[45];              /* 0xA173: clock time and address, in the order of enum in day.c */
    u8 parcel[6];               /* 0xA259 */
    u8 gifts[4];                /* 0xA25F */
    u8 marchers[10];            /* 0xA27F */
    u8 lights[48];              /* 0xAD29: three of 7 bytes, then their paths. The rules move them */
    u8 walls[144];              /* 0xB53E: 24 of low and high x, y, height */
    u8 beds[30];                /* 0xB819 */
    u8 ends[48];                /* 0xC7F9: what the end of a route does */
    u8 chief[6];                /* 0xCC31 */
    u8 homes[412];              /* 0xCD6A: where a thing belongs. Then kinds, turns, addresses of moves, pictures */
    u8 moves[288];              /* 0xCF06 */
    u8 texts[55];               /* 0xF026: the last three texts */
    u8 locks[11];               /* 0xF05D: door + 0x80 when it is locked */
} tab_t;
extern tab_t tab;
typedef struct { u16 from, size; } part_t;
extern const part_t tab_parts[];

#define TAB_KINDS   (tab.homes + 0x30)      /* 0xCD9A: moves and first picture of chief, guard, dog, prisoner */
#define TAB_TURNS   (tab.homes + 0x40)      /* 0xCDAA: direction * 9 + input */
#define TAB_MOVES   (tab.homes + 0x88)      /* 0xCDF2 */
#define TAB_SHAPES  (tab.homes + 0xB8)      /* 0xCE22: width + 1 in bytes, height, picture, mask */
#define MOVE(a)     (tab.moves + (u16)((a) - 0xCF06))

/* --- people and things that are on the screen ----------------------------------
 * The first six bytes are in the order of the original: a fault of a dog that loses its
 * food writes one place too early. */
typedef struct {
    u8 who;                     /* NONE: no one. 0 chief, 1 to 15 guards, 16 to 19 dogs, 20 to 25 prisoners, 26 up movable */
    u8 mode;                    /* 0xFF: no one. See below */
    u8 route, step;
    u8 to_x, to_y;
    u8 wait;                    /* passes before he thinks again */
    u8 y_first;
    u8 stuck;
    u16 move;                   /* address of his movement */
    u8 frame;                   /* 0x80: backwards */
    u8 input;                   /* 0x80: start a new movement */
    u8 facing;                  /* 0 up left, 1 up right, 2 down right, 3 down left. 4: he crawls */
    u16 x, y, h;
    u8 dress;                   /* his first picture */
    u8 pose;                    /* 0x80: mirrored */
    u16 sx, sy;                 /* pixels on the map */
    u8 room;
    u8 shown;                   /* he is in the window */
} actor_t;
enum { HUNTS = 1, HASSLES = 2, TO_FOOD = 3, SAW_BRIBE = 4, PICKS = 1, CUTS = 2, TO_DOOR = 0x40, BUSY = 0x80 };
enum { STOVE_PIC = 0, CRATE_PIC = 1, PRISONER_PIC = 2, DOG_PIC = 14, GUARD_PIC = 22, CHIEF_PIC = 30 };

extern actor_t actors[8];
#define hero (actors[0])
extern actor_t *me;

/* --- the state ------------------------------------------------------------------ */
typedef struct {
    u8 room;                    /* 0 is outdoors */
    u8 door;
    u8 map_x, map_y;            /* the window, in cells of 8 pixels */
    u8 part;                    /* where the map is between two cells, 0 to 3 */
    u8 part_shown;              /* the same, 0 in a room */
    u8 at_x, at_y, at_h;        /* the hero, in units of the map */
    u8 held[2];
    u8 doors[5];                /* of this room */
    u8 score[5];
    u8 tick;
    u8 bell;                    /* 0 always, 0xFF never, or a count */
    u8 bell_lit;
    u8 at_table, red, hands, cell, broken;   /* hands: passes until the hero goes by himself */
    u8 morale, morale_shown;
    u8 clock, night;
    u8 in_bed;
    u8 lock;                    /* the lock that he picks, index in tab.locks */
    u8 busy_until;
    u8 bribed;
    u8 beam;                    /* 0xFF: they search. 0x1F: they have him. Between: he hides */
    u8 beam_x, beam_y;
    u8 gift;
    u8 walker;                  /* who moves off the screen */
    u8 off_screen;              /* the route that changes is his */
    u8 food_time;
    u8 chance;
    u16 x, y, h;                /* the place that is tried */
} game_t;
extern game_t g;

/* The line of text. */
typedef struct {
    u8 list[17][2];             /* 0 is the one that shows, 16 has 0xFF as the end */
    u8 count;                   /* where the next one goes, 1 to 8 */
    u8 wait, at;
    u16 from;                   /* address of the next letter */
} text_t;
extern text_t text;
extern u8 line[32];             /* letters of the original's font */

/* What the view must know of a pass. It clears them. */
typedef struct {
    u8 scene;                   /* a new place: draw all */
    u8 room;                    /* the room has changed */
    u8 dark;                    /* a tunnel without a torch */
    u8 light;                   /* the original's colour: 7 day, 0x41 night, 5 night in a room, 2 tunnel, 1 dark */
    u8 blips[8], blip_count;
} show_t;
extern show_t show;
enum { BLIP_TAKE, BLIP_DROP, BLIP_BELL, BLIP_DOOR, BLIP_COMES };

/* The keys that walk in a direction: up left, up right, down right, down left. They are the
 * sums of the keys: up 1, down 2, left 3, right 6. */
#define WALK_KEYS { 1 + 3, 1 + 6, 2 + 6, 2 + 3 }

/* --- calls ------------------------------------------------------------------------ */
void rules_start(void);         /* once, when the tables are there: the state of the program at its start */
void rules_first(void);         /* the first game after the title */
void rules_new(void);           /* a new game, in a pass */
void rules_pass(void);          /* one turn of the main loop */
void rules_do(void (*f)(void)); /* f can give up the pass */
void rules_test(void);
extern u8 test_go[4];

/* The rest is between the files of the rules. */
u8 peek(u16 a);
void restart(void);             /* gives up the pass, as the original does */

void say(u8 n, u8 c);
void text_step(void);
void blip(u8 n);

void score_add(u8 n);
void morale_down(u8 n);
void reward_big(void);
void reward_small(void);
void light_choose(void);
void room_set(void);
void room_enter(void);
void outdoors(void);
void go_through(actor_t *a, const u8 *to);
u8 *door_at(u8 n);
void place(actor_t *a, u16 x, u16 y, u16 h);
#define place_again(a) place((a), (a)->x, (a)->y, (a)->h)
u8 eighth(u16 v);
u8 eighth_up(u16 v);

u8 target(u8 *r, u8 **at);
u8 route_byte(u8 route, u8 step);
void next_target(u8 *r);
void route_end(u8 *r);
void route_event(u8 *r);
void hero_route(u8 route, u8 step);
void hero_route_now(u8 route, u8 step);
void person_route(u8 who, u8 route, u8 step);
void hero_sleeps(void);

void people_near(void);
void people_far(void);
void person_leaves(actor_t *a);
void walk_far(void);
void behave(void);
void all_behave(void);
void hunt(void);

void all_move(void);
u8 blocked(void);
u8 touched(void);
void map_follow(void);
u8 door_near(const u8 *door);

void hero_input(void);
void to_cell(void);
void take_bribe(void);
void things_near(void);
void thing_home(u8 c);
u8 thing_out_of_place(u8 room);
u8 in_area(u8 n, const u8 *at);
void flag_check(void);

void new_day(void);
void event_step(void);
void lights_step(void);
void hide_check(void);

/* --- what the program around the rules gives ---------------------------------------- */
extern u8 rom_start[16];        /* the first bytes of the machine's own ROM. Route 0 is there */
u8 far_byte(u16 a);             /* the byte of the file at a, from 0x9B00 to 0xFADF */
u8 stick(void);                 /* up 1, down 2, left 3, right 6, fire 9, added */
u8 wants_to_stop(void);         /* CAPS SHIFT and SPACE: 1 when he said yes, 2 for no. 0: not pressed */
void escape_text(u8 has);       /* shows how the escape ends, and waits for a key */
u8 mask_byte(u8 x, u8 y, u8 row);       /* the pixels of the cell x, y of the map that nothing nearer hides, in that row */
extern u8 mask_x, mask_y, mask_h;       /* the depth for mask_byte */

#endif
