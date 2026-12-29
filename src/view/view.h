/* The picture of the world: 192 x 96 pixels at (32, 16) of a Layer 2 picture of 256 x 192.
 * All of these are in main memory (view.c) and call the banks. They use MMU0 to MMU3 while they
 * work and put them back, so an interrupt handler that runs then must not read those slots.
 *
 *     view_start();               once, after the original is in its pages
 *     seen_eye... rules...        a pass of the rules (seen.h has what they need from the view)
 *     view_keep();                after each pass, and once before the first picture
 *     view_page = PICTURE_B;      the first 8K page of the hidden picture
 *     view_make(part);            a whole new picture. part: how much of the pass has gone by, of 256
 */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "game/state.h"

void view_start(void);
void view_keep(void);
void view_make(uint8_t part) FASTCALL;

/* For the title page: the player's carrier at the place that it has there, turned by `angle` (65536 is
 * a full turn), over what is in rows 64 to 111. It has the colours 1 and 96 to 111 only, and needs no
 * view_keep. */
void view_title(uint16_t angle) FASTCALL;

extern uint8_t view_page;
extern uint8_t view_part;

/* Another scene has started, or a page of the display was over the view: the next view_keep starts
 * afresh, and nothing glides from the old scene to the new one. */
extern uint8_t view_fresh;

#endif
