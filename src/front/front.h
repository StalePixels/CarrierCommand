/* The front: title, options, saved games, surrender and the end of a game. In BANK_FRONT: main memory calls
 * each function with sp_far16. A result is a small number.
 *
 * The interrupt reads the keyboard (panel_tick). All functions but title_open and options_read are short.
 * Those that use the card turn the interrupts off for it and put them back. */
#ifndef FRONT_H
#define FRONT_H

#include <stdint.h>
#include "game/state.h"

/* --- main memory: shared.c --------------------------------------------- */
extern uint8_t title_ticks;             /* the caller sets it: 1/50 s since the last title_step */
extern uint8_t title_tune;              /* the caller sets it to 0 when the tune is over */

/* In the view's bank, with a function of this name in main memory that calls it. It draws the player's carrier,
 * THING(4), as the EYE sees it, on the picture `picture`. The sea is there already. It draws only on x 32 to 223,
 * y 64 to 111, with colours 0 to 15 and 96 to 111. The horizon is at y 64. angle: 65536 is a full turn. */
void view_title(uint16_t angle) FASTCALL;

/* --- at the start of the program --------------------------------------- */

/* The device and the keys, from CARRIER.CFG. Without a right file they are those of the original. It needs
 * the original's bank 2 in RAM and the bytes 0xB710 to 0xB721 and 0xB748 of the state. */
void *options_read(void);

/* --- the title --------------------------------------------------------- */

/* Makes the title page. Layer 2 is off until the second title_step. */
void *title_open(void);

/* Draws one picture of the title on `picture`, and takes the keys. */
#define TITLE_SHOW 0                    /* show the picture */
#define TITLE_STILL 1                   /* nothing new: leave what is on the display */
#define TITLE_TUNE 2                    /* show the picture, set title_tune to 1, start the tune */
#define TITLE_QUIET 3                   /* stop the tune. Layer 2 is off, there is nothing to show */
#define TITLE_ACTION 4                  /* start the action game */
#define TITLE_STRATEGIC 5               /* start the strategic game */
void *title_step(void);

/* After the start values of a game are in the state: no page is open. Then enter page 5 and call panel_reset.
 * Layer 2 is off and has the palette of the title: load the set of the game, draw, and turn it on. */
void *front_begin(void);

/* --- pages 0 to 3, once a pass ----------------------------------------- */

/* Draws PAGE in the window of `picture`, and does its work: 0 save, 1 load, 2 surrender, 3 delete. */
void *front_page(void);

/* A click at CLICK_X, CLICK_Y in the window on one of these pages: it chooses a saved game. */
void *front_click(void);

/* --- the end of a game, once a pass while GAME_ENDS is not 0 ----------- */
#define OVER_BOX 0                      /* draw the box over the window */
#define OVER_TITLE 1                    /* stop all sound, then the title */
void *over_step(void);

#endif
