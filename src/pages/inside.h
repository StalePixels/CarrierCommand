/* What the files of the pages share. */
#ifndef INSIDE_H
#define INSIDE_H

#include "draw/draw.h"
#include "game/names.h"
#include "game/pages.h"

/* A place in the window, as the two arguments of a drawing function. */
#define W(x, y) (32 + (x)), (16 + (y))
/* The same for a function that takes bytes. */
/* WORKAROUND(z88dk const-sum-overflow-warning): the plain form has no casts; zsdcc warns at a constant sum. */
#define P(x, y) (uint8_t)(32 + (x)), (uint8_t)(16 + (y))

/* The colours of the pages (tools/art/palette.py has their light). */
enum {
    SEA = 224, GRID = 225, SHALLOW = 226,
    GRID_MAIN = 228, NEUTRAL, NEUTRAL_LIGHT, OWN, OWN_LIGHT, ENEMY, ENEMY_LIGHT, SAND,
    BACK = 236, PANEL, STRIPE, HEAD, EDGE, DIM, GOOD, WARN, BAD, GOOD_DARK, WARN_DARK, BAD_DARK,
    SELECT = 248, STEEL_LIGHT, STEEL, STEEL_DARK, PALE, AMBER, CYAN, OWN_DARK,
    WHITE = 15, BLACK = 0
};

/* bank pages, called by pages.c */
void facts_make(void);
void page_1(void);              /* map, damage, fitting */
void over_1(void);
/* bank pages2 */
void page_2(void);              /* tables and texts */
void game_over_box(void);

/* Line drawings of the original (shape.c, bank pages). */
extern int16_t point_x[80], point_y[80];
void shape_read(uint8_t page, uint16_t at, int16_t x, int16_t y);
void shape_lines(uint8_t colour);
void shape_part(uint8_t first, uint8_t n, uint8_t colour);
void shape_face(const uint8_t *points, uint8_t colour);
void face_fill(uint8_t n, uint8_t colour);
extern int16_t face_x[20], face_y[20];
void face_edge(uint8_t n, uint8_t colour);
void rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t colour);  /* cut at the window */

void map_make(void);
void damage_make(void);
void fitting_make(void);

#endif
