/* Written by tools/art/build.py. */
#ifndef SIZES_H
#define SIZES_H

#define ART_SIZE 88234UL
#define ART_PAGES 94
#define CAMP_TILES 481
#define PANEL_CELLS 183
#define PANEL_TILES 91
#define PAGE_CAMP 96
#define PAGE_BASES 157
#define PAGE_PIECES 177
#define PAGE_FIGURES 185
#define PAGE_SMALL 188
#define PAGE_TABLES 189
#define PAGE_MASKS 190         /* unpacked masks of what is near. mask.h */
#define PAGE_CELLS 191         /* the painted tile of each cell of the camp, 54 x 34 words */
#define SMALL_THINGS 0x0000
#define SMALL_TILES 0x0800
#define SMALL_LETTERS 0x1360
#define SMALL_FLAGS 0x1800
#define SMALL_CLAPPERS 0x1A58
#define TABLE_MOOD0 0x0000
#define TABLE_MOOD1 0x0200
#define TABLE_MOOD2 0x0400
#define TABLE_MOOD3 0x0600
#define TABLE_SPRITES 0x0800
#define TABLE_PANEL 0x0980
#define TABLE_RANK 0x0B80
#define TABLE_CELLS 0x12AC
#define TABLE_SWAPS 0x141A
#define TABLE_STYLE 0x1456
#define INK_FLOOR 63
#define INK_PLASTER 68
#define OUTLINES { 2, 27, 41, 46, 47 }
#define OUTLINE_AT { { 1, 4 }, { 3, 6 }, { 5, 6 }, { 3, 6 }, { 1, 4 } }

#endif
