/* Every 8K page above 23 that the game uses. src/spooge.h has the pages of the start-up. */
#ifndef PAGES_H
#define PAGES_H

/* Layer 2: three pictures of 256x192, in 16K banks 9 to 11, 16 to 18 and 41 to 43. The title uses the first two. */
#define PICTURE_A 18
#define PICTURE_B 32
#define PICTURE_C 82

/* 24, 25: tables that the view makes at the start. 28 and 29 belong to the start-up. */
#define PAGE_VIEW_TABLES 24

/* The original's memory, from the player's file: bank n of the original is at two pages.
 * An address 0xC000 + x of bank n is at offset x. Bank 1 is empty. */
#define PAGE_ORIG_0 48
#define PAGE_ORIG_2 50
#define PAGE_ORIG_3 52
#define PAGE_ORIG_4 54
#define PAGE_ORIG_5 56
#define PAGE_ORIG_6 58
#define PAGE_ORIG_7 60

/* 16K banks of code. */
#define BANK_VIEW_KEEP 13       /* pages 26, 27: its start, and where everything is in a picture */
#define BANK_VIEW 22            /* pages 44, 45: what it keeps of each pass, and the polygons */
#define BANK_VIEW_FILL 23       /* pages 46, 47 */
#define BANK_RULES 31           /* pages 62, 63 */
#define BANK_RULES_2 32
#define BANK_RULES_3 33
#define BANK_PAGES 34           /* map, stores, damage and the other pages */
#define BANK_PAGES_2 35
#define BANK_PANEL 36           /* icons, gauges, radar, clicks */
#define BANK_FRONT 37           /* title, options, files */
#define BANK_SOUND 38
/* 78 to 81: the icons. 88, 89: BANK_PANEL_2 of panel.h. 90 to 95: the scene of the title. */
#define PAGE_ART 78

#endif
