/* The panel: input, icons, messages, score, gauges and radar. docs/map.md has the rules.
 *
 * Two files are in main memory, so that every bank can call them: shared.c and src/rules/helpers.c.
 * All others are in BANK_PANEL and BANK_PANEL_2, and main memory calls them with sp_far16. */
#ifndef PANEL_H
#define PANEL_H

#include <stdint.h>
#include "game/state.h"
#include "game/names.h"

#define BANK_PANEL_2 44         /* pages 88, 89. pages.h has BANK_PANEL */

/* --- main memory: shared.c --------------------------------------------- */

extern uint8_t pointer_shown;           /* 0: the stick steers the live vehicle */
extern uint8_t message_new;             /* counts each new text on the message line */
extern uint8_t readout_blank;           /* the position box has no values */
extern int16_t readout_x, readout_y;    /* what the position box shows */
extern uint16_t readout_heading;
extern uint8_t page_new;                /* counts each entry to a page */
extern uint8_t panel_change;            /* counts each pass and each click: panel_show has nothing to do before it changes */
extern uint8_t radar_new, radar_noise;

/* The lights of the icons, by the number of the icon. A lit icon of the bottom part ignores a click. */
extern uint8_t lights[9];
void light(uint8_t icon, uint8_t on) CALLEE;
uint8_t is_lit(uint8_t icon) FASTCALL;
void lights_off(uint8_t first, uint8_t count) CALLEE;
void lights_steering(uint8_t side) FASTCALL;    /* icons 18 and 19, from byte `side` of a record */

/* A message is an address of the original: from 0xC000 in its bank 4, below in its bank 2.
 * It stays for 20 passes. message_last ends the game. */
void message(uint16_t at) FASTCALL;
void message_last(uint16_t at) FASTCALL;
void message_pass(void);                /* once a pass, at its end */

/* A warning is the address of its age in WARNINGS. 1: it is a new one, and the alarm sounds. */
uint8_t warning(uint16_t at) FASTCALL;
/* One of the three warnings about an island. It writes the island's name in the text at `text_at` of
 * the original's bank 2, which stays in slots 2 and 3. */
void warning_island(uint8_t island, uint16_t at, uint16_t text_at) CALLEE;

void score_add(uint16_t points) FASTCALL;       /* 10000 at most */
void score_add_island(uint16_t points) FASTCALL;    /* nothing when the near island is the player's */

/* The autopilot takes the vehicle to its order. The pointer comes back when its view is on the display. */
void autopilot_on(thing_t *vehicle) FASTCALL;

/* --- BANK_PANEL: input.c, click.c, window.c ---------------------------- */

void panel_reset(void);                 /* the start of a game: the pointer at its place, no click */
void panel_tick(void);                  /* once in each 1/50 s, from the interrupt. It never enables interrupts */
void panel_keys(void);                  /* once a pass, before panel_click: speed keys and unit keys */
/* Once a pass. Its result is not 0 after a click on PAUSE: show the panel, call sound_stop, then panel_pause. */
void *panel_click(void);
void panel_pause(void);                 /* comes back when the game goes on */
void page_enter(uint8_t sub_page) FASTCALL;     /* the sub-page of the present view. For code in the bank */
void *page_open(void *sub_page);        /* the same for main memory: sp_far16_ptr(page_open, (void *)n, bank) */
/* Once in each pass that draws the 3D view, after view_seen: the position box and the radar get the values of the pass.
 * It takes a random number where the original's radar does, when that is damaged. */
void panel_readout(void);

/* --- BANK_PANEL_2: show.c, radar.c, setup.c ---------------------------- */

/* After each load of the groups `icons` and `icons2`: it puts the cells of each icon side by side, so picture_put can
 * draw it, and makes the sprite of the pointer. It writes on the hidden picture. */
void panel_start(void);
void panel_forget(void);                /* the pictures have something else on them now: panel_show draws all again */
void panel_show(void);                  /* brings the picture `picture` up to date, all but the window */

#endif
