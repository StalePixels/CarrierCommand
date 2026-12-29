/* What the rules need from the view: the exact whole numbers that the original's 3D code leaves
 * in the state. It draws nothing. Page `seen`. Once in each pass of the rules, in this order:
 * seen_eye, view_seen, and seen_sight when a shot looks for its target. */
#ifndef SEEN_H
#define SEEN_H

#include <stdint.h>
#include "game/state.h"

/* The original's own tables, from bank 5: view_start copies them once. */
#define SEEN_FINE_LOW 0         /* 0x6B00: a quarter of the sine, 16384 = 1 */
#define SEEN_FINE_HIGH 256
#define SEEN_SINE 512           /* 0x6D00: a full turn, 127 = 1 */
#define SEEN_LOG_LOW 768        /* 0x5D00: 256 * log2(n) */
#define SEEN_LOG_HIGH 1024
#define SEEN_POWER 1280         /* 0x5F00: 256 * 2^(n / 256) - 256 */
extern uint8_t seen_table[1536];

extern uint16_t seen_look;      /* what the last seen_eye added to the heading of the carrier */

void *seen_start(void);         /* once: the tables */
void *seen_eye(void);           /* the thing at (0xB8F9) to the camera at 0xB723 */
void *view_seen(void);          /* every thing in the world as the camera sees it */
void *seen_clear(void);         /* the page of the display changes: forgets the island's place */
void *seen_sight(void);         /* 1 when a thing is under the sight: it is in 0xB9BF and 0xB9C1 */

#ifdef HOST
int16_t seen_16(int16_t v, int8_t a);
int16_t seen_14(int16_t s, int16_t v);
#else
/* seen_mul.asm. floor(v * a / 128), for v from -16384 to 16383. */
int16_t seen_16(int16_t v, int8_t a) __z88dk_callee;
/* abs(s) * (abs(v) & 0x3FFF) / 16384, cut, with the sign of the product. */
int16_t seen_14(int16_t s, int16_t v) __z88dk_callee;
#endif

#endif
