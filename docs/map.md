# The map of the original

`The Great Escape.tap`, 50366 bytes: The Great Escape, Denton Designs for Ocean, 1986, for a 48K Spectrum. This page says what is in the file and how the game plays. Addresses are those of the running game. `tools/map/memory.py` builds that memory from the tape, and `tools/map/map.json` has every item with its place in the file.

A published disassembly, [dpt/The-Great-Escape](https://github.com/dpt/The-Great-Escape), names most of the routines and tables. The facts here were checked against the tape and against the running code.

## The tape

The data is plain. A BASIC loader starts code with no headers after it.

| Place | What | Address when the game runs |
|---|---|---|
| `3:17`, `254:17` | headers of the BASIC loader and of the block `b1` | |
| `24:226` | the BASIC loader | |
| `275:1770` | the loader | |
| `2049:18` | a part of the loader | |
| `2071:6912` | the loading screen | 0x4000 |
| `8987:4610` | data. Its first 4 bytes and its last 2 lie under other blocks | 0xE764 |
| `13601:2`, `13607:4` | parts of the loader | |
| `13615:30000` | data and code | 0x5B00 |
| `43619:5940` | data and code | 0xD030 |
| `49563:802` | the end of the music. From byte 384 on: the start, the readers of keys and joysticks, and 142 bytes that nothing uses | 0xF960, then 0xFDE0 |

The loader puts the blocks 0x300 higher, then the start code moves 40928 bytes down to 0x5B00 and jumps to 0xF163. The byte at 49947 is in no item: it is in front of the start code, and nothing uses it.

## The data

| Address | What | Form |
|---|---|---|
| 0x5B00 | 218 large tiles | 4 x 4 numbers of small tiles, by rows |
| 0x69AE | stove, crate, stove | x, y, height as words, picture, 0. The game keeps their place here |
| 0x6B79 | the beds of six prisoners | addresses in the rooms |
| 0x6B85 | 10 sizes of rooms | high x, low x, high y, low y |
| 0x6BAD | 52 addresses of rooms, room 1 first | rooms 6, 26 and 27 are not used. Many tunnels share a room |
| 0x6C15 | the rooms | size, count and boxes (low x, high x, low y, high y) that nobody enters, count and numbers of masks, count and objects (number, column, row) |
| 0x7095 | 54 addresses of objects | |
| 0x7101 | the objects | width, height, tiles by rows. 0 is no tile. 0xFF n t: n and 0x80: n tiles t. n from 0x40 to 0x4F: t, t+1, and so on |
| 0x7612 | 26 people | who, room (0xFF: nowhere), x, y, height, route, step |
| 0x76C8 | 16 things | number, room (0x3F: nowhere), x, y, height, x and y on the screen |
| 0x7738 | 46 addresses of routes, then the routes | below 40 (without bit 7) a door, else a place + 40. 0xFF ends |
| 0x783A | 78 places | x, y |
| 0x78D6 | 62 pairs of doors | room * 4 + direction, x, y, height. The other half of a pair is the other side |
| 0x7AC6 | where the hero stands in the cell | |
| 0x7DCD | 20 addresses of texts | the font's numbers, 0xFF ends. The last three are at 0xF026 |
| 0x7F00 | 79 tiles of the panel | 8 bytes, then the colour |
| 0x8218 | 111 tiles of masks | |
| 0x8590 | the small tiles outdoors | 8 bytes. A large tile below 45 counts from 0x8590, from 139 to 203 from 0x90F8, the rest from 0x8A18 |
| 0x9768 | the small tiles of rooms | |
| 0x9EE4 | where he may be on a route | route and address of a list. In a list: 0x80 + room, or an area |
| 0x9F15 | three areas | low and high x, low and high y |
| 0xA147, 0xA153 | the clapper of the bell, two pictures | 8 x 12 |
| 0xA173 | 15 events of the day | clock time, address |
| 0xA25F | what is in the parcels, in this order | purse, snips, bribe, compass |
| 0xA27F | the ten who march | |
| 0xA5CE | 11 texts of an escape | screen address, length, letters |
| 0xA69E | the font, 37 letters | 0 is also O. Then 1 to 9, A to N, P to Z, space at 35, full stop |
| 0xAD29 | three searchlights and their paths | x, y, time, direction, step, address. A path: time, direction. 0xFF ends |
| 0xAF3E | the shape of a light | 16 x 16 cells |
| 0xB53E | 24 walls outdoors | low and high x, y, height, in units of the map. From 12 to 18: the wires |
| 0xB819 | the first place of ten people on a new day | room, x, y |
| 0xBCEE | the camp | 54 x 34 large tiles |
| 0xC7F9 | what the end of a route does | route, action |
| 0xCC31 | the chief on his way to the cell | |
| 0xCD6A | where each thing belongs | room, x, y |
| 0xCD9A | the moves and the first picture of chief, guard, dog, prisoner | |
| 0xCDAA | the movement for a direction and a key | direction * 9 + key. 0x80: backwards |
| 0xCDF2 | 24 addresses of movements | |
| 0xCE22 | 38 pictures of people, stove and crate | width in bytes + 1, height, picture, mask |
| 0xCF06 | the movements | length, direction before, direction after, direction of the map, then x, y, height, picture (0x80: mirrored) for each step |
| 0xD026 | the pictures and masks of people | rows from the top. In a mask, 1 is what is behind |
| 0xDA29, 0xDA6B | the flag, two pictures | 24 x 25 |
| 0xDD69 | the colour of each thing | |
| 0xDD7D | 16 pictures of things | as at 0xCE22 |
| 0xDDDD | the pictures and masks of things | |
| 0xE55F | 30 masks of what is near | width, then tiles of 0x8218 by rows. 0x80 + n t: n times t |
| 0xEA7C | 47 masks in rooms | mask, low and high column, low and high row, x, y, height |
| 0xEBC5 | 30 addresses of masks | |
| 0xEC01 | 58 masks outdoors | as in rooms |
| 0xF05D | 9 locked doors | door + 0x80 when locked. The first two are the gates of the yard |
| 0xF076 | 18 rows and columns of the panel | screen address, count (0x80: down), tiles |
| 0xF446 | 8 texts of the menu | |
| 0xF546, 0xF7C7 | the tune, two voices | a note for each step, 0xFF ends |
| 0xFA48 | the notes | the wait of the player, high byte first |

## The picture

The window has 23 x 16 cells, at column 7 and row 2. Outdoors it is a part of the camp: a map of 216 x 140 cells. The tiles at 0xBCEE start at its row 4, and nothing is above them.

- A place x, y, height is at pixel 2 * (0x200 + y - x), 0x800 - x - y - height of the map. For things and masks outdoors a unit is 8 of these.
- The window starts at `map_x`, `map_y` in cells, and at pixels 8, 0 of that cell for part 0, 4, 2 for part 1, 8, 4 for part 2 and 4, 6 for part 3. A step of the hero moves it by 4 pixels across and 2 down, always, and it stops at 0 or 192 across and 0 or 124 down. It moves only when he does. After a door it is put so that he is 11 cells from the left and 6 from the top.
- In a room, `map_x`, `map_y` is 116, 234, and the picture has the objects on empty cells.
- People and things are drawn from back to front. One is in front of another when its x or y is less.
- A mask hides a person or thing when it is over the cells of the mask, its x is more than the mask's, its y is not less, and its height is less.
- Colours: white by day, bright blue at night, cyan in a room at night, red in a tunnel with a torch, blue in one without. Then the tunnel is not drawn, but people are. A light makes its cells yellow.

## Time

Nothing paces the main loop. The time of a pass, in T-states, measured in MAME's Spectrum and rounded:

| | |
|---|---|
| outdoors | 100000 |
| in a room | 140000, with a loop that waits |
| each person in the window | 52000 |
| each other person who is near | 15000 |
| the window is between two cells: parts 1 and 3 | 127000 |
| the window moves | 82000 |
| a stroke of the bell | 32000 |

So a second has 5 to 18 passes. A new place opens as a box from the middle, in about 1240000 T-states.

A tick is one pass. Every 64 ticks the clock goes on by one, from 0 to 139. The ticks start at the menu, so the first day starts at another tick each time.

## The day

| Clock | |
|---|---|
| 0 | it is day. Morale -25 |
| 8 | the bell, everyone gets up |
| 12 | a parcel comes, when the last one is gone |
| 16, 20 | roll call, and the check |
| 21, 36 | breakfast, and its end |
| 46, 64 | the gates of the yard open for exercise, and all go back |
| 74, 78 | roll call and check |
| 79 | the gates close. All go to bed |
| 98 | four guards go to the huts |
| 100 | night |
| 130 | the four guards come out |

A game starts at clock 7 with all in bed. At the check, the hero must be at x 114 to 123, y 106 to 113. If not, the bell rings and all guards run after him.

## The order of a pass

Morale at 0 or 1: no more control. BREAK: "CONFIRM". The text line. The keys. Where the hero is: the flag, and an escape. One of those who are not on the screen moves. All who are on the screen think. Those too far away leave the screen, those near enough come. Things in the window are marked. Everyone moves. The window. The text line again. The picture. The searchlights. The flag goes up or down by one on every second tick. The clock. The bell strikes three times in a pass, and every second stroke sounds.

A change of place, an arrest or a new game gives up the pass and starts at the top.

## People

There are 26: the chief (0), guards (1 to 15), dogs (16 to 19), prisoners (20 to 25). Up to 7 are on the screen with the hero. One comes when he is within 8 cells of the window and leaves at 9. The others move one at a time, 2 units outdoors or 6 in a room.

- Someone walks to the next door or place of his route: along one axis until it is less than 3 away, then along the other. At a wall he takes the other axis first. When he hits someone he turns to the left and waits 5 passes.
- Route 0xFF has no aim: one of eight places at random, from `step`. A random number is the low half of the next byte from 0x9000 to 0x90FF.
- At the end of a route guards 1 to 11 turn round. For the others the table at 0xC7F9 has an action: walk in an area, go to bed, sit at the table, and so on. Who sits or sleeps is a part of the picture of the room.
- A guard sees the hero outdoors when he faces him and is on the same line, within one unit. In a room he always does. With the red flag, the bell rings and all guards on the ground run after him. With the green flag, while the player has control, the guard follows him. In a uniform only the chief sees him.
- A thing on the ground outdoors, or one in a room where it does not belong, makes them run too. Not the food or the green key.
- A bribe makes a prisoner come. When he has it, the guards look at him.
- Dogs go to food. After 255 passes with poison, or 32 without, it is found.
- Who touches the hero while he runs after him arrests him.

## The hero

Keys: up 1, down 2, left 3, right 6, fire 9, added. 10 takes a thing, 11 drops the first one, 12 uses the first, 15 the second. After 31 passes with no key he follows the routine of the camp by himself, when the flag is green.

- Where he may be depends on his route and its step. In the night only room 2 is right.
- **Things.** Snips: near a wire, 96 ticks, then he crawls through. Shovel: opens the tunnel of room 50. Lockpick: 255 ticks. Papers: at the main gate, in uniform, they let him out. Without the uniform it is the cell. Torch: light in a tunnel. Keys: red opens door 22, yellow 13, green 14. Parcel: gives what is in it.
- **Score.** 50, and 10 morale, for each use that works. 5 and 5 for a new thing. 1 for each room. Morale is 112 at most. It falls by 35 for the cell, 5 for each thing that is found, 10 for a searchlight.
- **The cell.** All things that he has, and those that lie in the camp, go back to their first place. A new day starts at clock 7. The chief comes and lets him out.
- **Escape.** Past x 1736 or y 1096 of the map in pixels. With compass and papers or compass and purse he wins. With the uniform he is shot, and it is a new game. Else it is the cell.

## The searchlights

Three lights go along their paths at night, 2 cells across and 1 down in a pass. One has the hero when he is in its middle. Then it follows him, one cell in a pass, and the bell rings. He gets away when something hides the middle of him for 31 passes, or in a room.

## Sound

The speaker only.

| Sound | Changes | Wait |
|---|---|---|
| a thing is taken | 48 | 48 |
| a thing is dropped | 48 | 64 |
| the bell | 37 | 48 |
| someone goes through a door | 32 | 48 |
| someone comes to the room | 32 | 64, then the sound of a door |

A change is one half of a wave: 16 T-states for each count of the wait, and 33 more. The tune plays only at the menu: 24 x 255 turns of a loop for each step of the two voices, with the flag and the keys between them.

## Faults of the original

The new game has these too.

- A thing that lay in the camp when he was arrested, after he had once held it, goes back to the wrong place: its flag is counted in its number. This writes over routes, and people then walk oddly.
- The guards who see a thing outdoors read the numbers of those after it one byte early.
- A dog that loses its food writes its next aim one byte too early.
- At a distance of exactly 3 a person turns to the other axis too soon.
- The sixth prisoner stands at breakfast.
- After he has cut a wire he faces up and left.
- A bribe can go to a stove or the crate, which then walks.
- A uniform is gone after a tunnel.
- Stoves and the crate stay where they are in a new game.
- The first limit of an escape depends on his height by one pixel.
- A door in the open is one unit wider on one side when its number is a multiple of 64.
- Keys and lockpick outdoors can take the door after the gates by mistake, at one distance.

These are not kept, because what they do depends on the code and the picture of the original:

- A crawling man who touches someone gets a movement from the wrong table. Here he turns as one who walks.
- Someone who reaches a door at a distance of exactly 3 takes a door from the wrong memory. Here he goes on until he is nearer.

Route 0 means that someone stands still. When a guard with that route stops following the hero, the original reads his next aim from the start of the Spectrum's ROM. The game reads the start of the Next's ROM, which differs from it in some bytes.
