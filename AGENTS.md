# TheGreatEscape

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/TheGreatEscape.nex`. `make release` builds `build/release/TheGreatEscape.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`test_go`, `pictures_made`, `passes_made` and `frames_most` in `src/main.c` are for the tests.

It is a new engine that plays the original from the player's tape file. `docs/map.md` says what is in that file and how the original plays. Read it first.

| Path | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start, the time, the way from the menu through the game |
| `src/mask.c`, `src/sound.c` | main memory | what is nearer than a person; the sounds and the tune |
| `src/rules/` | bank 16. `state.c` and `tables.c` in main memory | the rules |
| `src/view/` | bank 17 | the world, people and things, the searchlights |
| `src/art/load.c` | bank 18 | the start: it brings the art and the original together |
| `src/menu/` | bank 19 | the panel, the menu, the choice of keys, the questions |
| `src/game.h` | | the pages, and what the banks call |
| `tools/map/` | | the map of the tape, and the decoders of its pictures |
| `tools/art/` | | the programs that paint, and `build.py`, which packs |
| `data/art.bin` | in the NEX, after the program | the art, packed |

**The rules change the state and never the picture. The picture reads the state and never changes it.** `src/rules/rules.h` names all of the state. It compiles on a computer too, and the test of the rules needs that: no Next header, no picture and no time in `src/rules/`.

**Memory.** The program needs 2 MB. Nothing reads the card after the start, so the ROM is out from then on and the ULA screen and the tilemap have bank 5.

| Pages | What |
|---|---|
| 10, 11 | the ULA screen with the light; the map and the tiles of the panel |
| 18 to 23, 24 to 29 | two pictures of Layer 2. The camp has one, and a room goes to the one that is hidden |
| 32 to 39 | the four banks of code |
| 48 to 52 | the original from 0x5B00 to 0xFADF. The first two are always in MMU0 and MMU1: `AT(a)` is the byte that the original has at address `a`. The rules change people, things and rooms there |
| 96 to 189 | the art. `src/art/sizes.h`, which `build.py` writes, has the places |
| 190 | the masks, unpacked: `src/mask.h` |
| 191 | the painted tile of each cell of the camp |

MMU2 and MMU3 are windows: every function maps what it needs there. An interrupt uses neither.

**Time.** `time_of_pass` works out how long the original takes for a pass, from where the hero is and who is in the window. `pass_shown` takes frames from that until it is used up. On each frame the view puts the window and the people between their last place and the new one. At 60 Hz a frame counts for less. The panel is drawn after the first picture of a pass, and the rules start right after the last one, so that no frame has all of the work. A part of the view that grows must stay inside a frame together with what is beside it: run `stage.sh` with `ESCAPE_TIMES=1` to see the parts.

**The camp** scrolls with the offset registers of Layer 2. The picture of 256 x 192 wraps, and `need` in `world.c` draws only the columns and rows of cells that come in.

**People and things.** `figures_list` makes a list from back to front after a pass. `figures_make` prepares the sprites of one picture in the set of patterns that is not shown, and `figures_send` shows it. When a mask is over someone, `tile_cover` takes the hidden pixels out of a copy.

**The light** is a circle on the ULA screen. The hardware adds its colour to Layer 2 (NextReg 0x15, mode 6). People in the light have their colours of the day.

**The sounds** are tones on the AY with the pitch and the length of the original's. The interrupt of a video line ends them.

**Faults of the original are kept**, with a comment at each. `docs/map.md` lists them, and those that are not kept. The test compares every byte of the state, so a change of a rule shows at once.

**After a change to the art:** run `python3 tools/art/build.py`. It needs the tape file, Pillow and Docker, and writes `data/art.bin` and `src/art/sizes.h`. `look.py` has all colours. The painters write a sheet when you run them alone. `loading.py` paints the loading screen; after it, `tools/masks.py palette loading art/loading/screen.png` and `tools/masks.py make loading`.

**After a change to the map** in `tools/map/`, run `items.py`, then `check.py`.
