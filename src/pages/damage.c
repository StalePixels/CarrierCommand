/* The damage page: the carrier from three sides, or the list of repair rates. */
#include "pages/inside.h"

#define CARRIER_DRAWING 0xC067          /* bank 3 */
#define BLINK U8(0xB938)                /* bit 0: the repair systems are chosen, then the light goes round */
#define NOBODY 0xFF

/* The systems, by number: superstructure, radar, turret, laser cannon, surface missiles, lift, engine, repair.
 * Each face: the system, how many corners, the points of the drawing. The large ones come first. */
static const uint8_t faces[] = {
    0, 5, 1, 2, 3, 4, 5,                /* the hull from the front, the side and above */
    0, 4, 15, 16, 17, 18,
    0, 4, 45, 46, 47, 48,
    2, 4, 7, 8, 9, 10,                  /* the tower */
    2, 4, 25, 26, 27, 28,
    2, 4, 55, 56, 57, 58,
    1, 4, 27, 37, 36, 35,               /* in it, from the stern: radar, missiles, laser */
    4, 4, 38, 39, 40, 41,
    3, 4, 42, 43, 34, 33,
    1, 4, 62, 74, 75, 65,
    4, 4, 73, 72, 71, 70,
    3, 4, 69, 68, 64, 63,
    5, 4, 20, 21, 22, 23,
    5, 4, 50, 51, 52, 53,
    6, 4, 11, 12, 13, 14,
    6, 4, 29, 30, 31, 18,
    6, 4, 76, 77, 78, 79,
    NOBODY
};
/* Its lines: the system, the first point, how many. */
static const uint8_t lines[] = {
    0, 1, 6, 0, 15, 5, 0, 45, 5,
    2, 7, 4, 2, 25, 4, 2, 32, 4, 2, 55, 13,
    1, 36, 2, 4, 38, 4, 3, 42, 2, 4, 72, 4, 3, 68, 4,
    5, 20, 5, 5, 50, 5,
    6, 11, 4, 6, 29, 3, 6, 76, 4,
    NOBODY
};

static void heading(uint8_t rows)
{
    window_fill(BACK);
    box(P(0, 0), 192, rows, HEAD);
    ink = WHITE;
    paper = CLEAR;
}

/* The system that is white, NOBODY for none. */
static uint8_t chosen(void)
{
    if (BLINK & 1)
        return BLINK >> 1 & 7;
    return DAMAGE_SYSTEM;
}

static void drawing(void)
{
    static uint8_t dark[8], light[8];
    const uint8_t *s;
    uint8_t i, c, white = chosen();

    heading(8);
    text(PAGE_ORIG_4, 0xDFE7, P(49, 1));
    ink = CYAN;
    text(PAGE_ORIG_4, 0xDFED, P(1, 10));
    text(PAGE_ORIG_4, 0xDFF9, P(97, 10));
    text(PAGE_ORIG_4, 0xE000, P(97, 50));
    for (i = 0; i != 8; i++) {
        c = CONDITION(i);
        dark[i] = c < 33 ? BAD_DARK : c < 67 ? WARN_DARK : GOOD_DARK;
        light[i] = c < 33 ? BAD : c < 67 ? WARN : GOOD;
        if (i == white) {
            dark[i] = STEEL_LIGHT;
            light[i] = WHITE;
        }
    }
    shape_read(PAGE_ORIG_3, CARRIER_DRAWING, 0, 0);
    /* The sea at the hull, from the front and the side. */
    box(P(4, 37), 40, 4, SEA);
    box(P(60, 37), 108, 4, SEA);
    for (s = faces; *s != NOBODY; s += s[1] + 2)
        shape_face(s + 1, dark[*s]);
    for (s = lines; *s != NOBODY; s += 3)
        shape_part(s[1], s[2], light[*s]);
}

#define SYSTEM_NAMES 0x997B             /* bank 2: the addresses of the names of the eight systems */

static void rates(void)
{
    static const uint8_t lights[3] = { STEEL, SELECT, AMBER };      /* low, middle, high */
    uint8_t i, k, y, rate, c;

    heading(8);
    text(PAGE_ORIG_4, 0xE008, P(49, 1));
    frame(P(0, 0), 192, 96, EDGE);
    ink = CYAN;
    text(PAGE_ORIG_4, 0xE00E, P(9, 9));
    text(PAGE_ORIG_4, 0xE022, P(113, 17));
    for (i = 0, y = 24; i != 8; i++, y += 8) {
        rate = REPAIR_PRIORITY(i);
        if (rate > 2)
            rate = 0;
        box(P(4, y), 184, 7, i & 1 ? PANEL : STRIPE);
        c = CONDITION(i);
        ink = c < 33 ? BAD : c < 67 ? WARN : PALE;
        orig_map(PAGE_ORIG_2);
        text(PAGE_ORIG_2, *(const uint16_t *)ORIG(SYSTEM_NAMES + 2 * i), P(10, y + 1));
        for (k = 0; k != 3; k++) {
            box(P(112 + 24 * k, y), 16, 7, STEEL_DARK);
            box(P(113 + 24 * k, y + 1), 14, 5, k == 2 - rate ? lights[rate] : BACK);
        }
    }
}

void damage_make(void)
{
    if (REPAIR_LIST)
        rates();
    else
        drawing();
}
