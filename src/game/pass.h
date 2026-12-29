/* One pass of the game, in the order of docs/map/time.md. It draws nothing. */
#ifndef PASS_H
#define PASS_H

#include <stdint.h>

extern uint8_t scene;           /* a CAMERA_ value of rules/objects.h: what the window shows on a page of the world */
extern uint8_t noise;           /* the vehicle is near the limit of its radio: noise lies over the picture */

void pass_first(void);          /* before the picture: camera, stick, what the page leaves in the state */
/* After the picture has been on the display for its time. */
#define PASS_ON 0
#define PASS_PAUSE 1            /* the player clicked PAUSE */
#define PASS_OVER 2             /* the game is at its end: the title */
uint8_t pass_rest(void);

/* A click with CONTROL moves the chart. In BANK_PAGES_2, as the noise. */
void *map_drag(void);
void *noise_full(void);         /* the picture of a vehicle that is lost */
void *noise_over(void);

#endif
