/* Drawing on Layer 2, in main memory: every bank can call it.
 *
 * Slots: rows of the picture are in MMU slots 0 and 1 (64 rows, a pixel at (y & 63) * 256 + x),
 * a bank of the original in slots 2 and 3, main memory in 4 and 5, the calling bank in 6 and 7.
 * The interrupt uses no memory below 0x8000 but what it maps and puts back, and not the zxnDMA.
 * slots_home() before a call of NextZXOS.
 *
 * Every function here leaves other pages in slots 0 and 1. The texts and picture_put also leave slots 2 and 3
 * with another bank, so call orig_map again before you read ORIG after one of them. */
#ifndef DRAW_H
#define DRAW_H

#include <stdint.h>
#include "game/state.h"

extern uint8_t picture;                 /* first 8K page of the picture to draw on: the hidden one */

void third_map(uint8_t third) FASTCALL;         /* rows 64 * third on, in slots 0 and 1 */
void orig_map(uint8_t page) FASTCALL;           /* PAGE_ORIG_n: that bank in slots 2 and 3 */
void slots_home(void);
#ifdef HOST
/* On the host: the pages of the original's banks, those of the pictures, and a call for each text with
 * its font (0 small, 1 tiny, 2 tall, 3 double), its letters and its place. */
extern uint8_t host_banks[128][8192], host_picture[96][8192];
extern const uint8_t *host_orig;
extern void (*host_text)(uint8_t font, const char *s, int16_t x, int16_t y);
#define ORIG(a) (host_orig + ((a) & 0x3FFF))
#else
#define ORIG(a) ((const uint8_t *)(0x4000 | ((a) & 0x3FFF)))    /* an address of the mapped bank */
#endif

/* The window is x 32 to 223, y 16 to 111. Places are on the display for all of these. */
void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour) CALLEE;    /* w 0: 256 */
void window_fill(uint8_t colour) FASTCALL;
void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour) CALLEE;  /* one pixel */
void window_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t colour) CALLEE;    /* cut at the window */
void dot(uint8_t x, uint8_t y, uint8_t colour) CALLEE;

/* One bit a pixel, w bytes a row, from memory that is mapped. CLEAR: that colour is not drawn. */
#define CLEAR 227
void bits(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *from, uint8_t ink, uint8_t paper) CALLEE;
/* The same for up to 8 pixels by 14 rows, one byte a row, with no paper, cut at the window. */
void window_bits(int16_t x, int16_t y, uint8_t w, uint8_t h, const uint8_t *from, uint8_t ink) CALLEE;
/* A finished picture (disk.h), 227 is transparent. */
void picture_put(uint16_t number, uint8_t x, uint8_t y) CALLEE;

/* Texts. The colours stay until the next change. A text is one of the original's, by its bank page and address,
 * with the codes of the word list and the island names; or a string of our own digits. */
extern uint8_t ink, paper;
extern uint8_t text_x;                  /* where the last text of the small font ended */
extern uint16_t text_next;              /* the address after the end of the last text of the original */
void text(uint8_t page, uint16_t at, uint8_t x, uint8_t y) CALLEE;              /* the small font, 6 a letter */
void text_own(const char *s, uint8_t x, uint8_t y) CALLEE;
void text_tiny(uint8_t page, uint16_t at, int16_t x, int16_t y) CALLEE;         /* these three are cut at the window */
void text_tall(uint8_t page, uint16_t at, int16_t x, int16_t y) CALLEE;
void text_double(uint8_t page, uint16_t at, int16_t x, int16_t y) CALLEE;
uint8_t name_read(uint8_t island) FASTCALL;     /* its length. Then text_tiny, tall and double print it for page 0 */
void draw_start(void);                  /* once, when the original's banks are in RAM */

#endif
