/* Arithmetic, bearings and ranges that all rules use. Each of the three banks of rules has its own copy of common.c,
 * through common_31.c, common_32.c and common_33.c, so that none is in main memory. RULES_BANK is the bank that a file
 * is in, and the names below get its number.
 *
 * The tables of sines, logarithms and the like stay in the player's file: table8(PAGE_ORIG_n, address)
 * maps that bank in slots 2 and 3 and reads one byte. So a call here can leave another bank there. */
#ifndef COMMON_H
#define COMMON_H

#include "game/state.h"
#include "game/names.h"
#include "game/pages.h"
#include "game/rnd.h"

#ifdef HOST
#define ADDRESS(p) ((uint16_t)((const uint8_t *)(p) - mem))
#else
#define ADDRESS(p) ((uint16_t)(p))
#endif
#define THING_AT(a) ((thing_t *)AT(a))

/* Seven bytes: an order, or a number, then a place. */
typedef struct {
    uint8_t order;
    place_t x, y;
} PACKED point_t;
#define POINT_AT(a) ((point_t *)AT(a))

typedef struct {
    int8_t x, y;                /* in island units */
    uint8_t flags;
    uint8_t part[3];            /* control centre, building, runway or third part */
    uint8_t back, on;           /* links: two signed steps of 4 bits each */
} PACKED island_t;
#define ISLAND(n) ((island_t *)AT(ISLANDS_AT + (uint8_t)((n) << 3)))    /* 8 bits, as in the original */
#define ISLAND_PLAYER 0x01
#define ISLAND_ENEMY 0x02
#define ISLAND_NEUTRAL 0x04
#define ISLAND_VOLCANO 0x10
#define ISLAND_BASE 0x80                /* it has a base */
#define ISLAND_TYPE(i) ((uint8_t)((i)->flags >> 5 & 3))         /* 0 home, 1 defence, 2 resource, 3 factory */

#ifdef RULES_BANK
#define COPY_OF_2(name, bank) name##_##bank
#define COPY_OF(name, bank) COPY_OF_2(name, bank)
#define angle_of COPY_OF(angle_of, RULES_BANK)
#define bearing_to COPY_OF(bearing_to, RULES_BANK)
#define bearing_to_point COPY_OF(bearing_to_point, RULES_BANK)
#define island_place COPY_OF(island_place, RULES_BANK)
#define near_place COPY_OF(near_place, RULES_BANK)
#define near_point COPY_OF(near_point, RULES_BANK)
#define near_thing COPY_OF(near_thing, RULES_BANK)
#define place COPY_OF(place, RULES_BANK)
#define place_put COPY_OF(place_put, RULES_BANK)
#define product COPY_OF(product, RULES_BANK)
#define sign COPY_OF(sign, RULES_BANK)
#define sines COPY_OF(sines, RULES_BANK)
#define sines_byte COPY_OF(sines_byte, RULES_BANK)
#define size8 COPY_OF(size8, RULES_BANK)
#define table8 COPY_OF(table8, RULES_BANK)
#endif

uint8_t table8(uint8_t page, uint16_t at);
#define word_of(page, at) ((uint16_t)(table8(page, at) | (uint16_t)table8(page, (at) + 1) << 8))

int8_t sign(int8_t v);                                  /* 2:A8C3 */
uint8_t size8(int8_t v);                                /* 2:A8CC; 128 for -128 */
int16_t product(int8_t a, int8_t b);                    /* 0:F747, a * b / 128, rounded */
void sines_byte(uint8_t angle, int8_t *sine, int8_t *cosine);           /* 2:A981 */
void sines(uint16_t angle, int8_t *sine, int8_t *cosine);               /* 2:A98E */

int32_t place(const place_t *p);
void place_put(place_t *p, int32_t v);
int32_t island_place(int8_t unit);                      /* 2:A805, island units to a place */

uint8_t angle_of(int16_t dx, int16_t dy);               /* 0:E84E, 0 north, 64 east */
uint8_t bearing_to(const thing_t *from, const thing_t *to);             /* 6:ED6D */
uint8_t bearing_to_point(const thing_t *from, const point_t *to);       /* 6:ED77 */

/* 1: both distances are below the limit. They leave the limit in RANGE_LIMIT. */
uint8_t near_place(const thing_t *t, const place_t *x, const place_t *y, uint16_t limit);     /* 6:EC54 */
uint8_t near_thing(const thing_t *t, const thing_t *other, uint16_t limit);             /* 6:EBFA */
uint8_t near_point(const thing_t *t, const point_t *point, uint16_t limit);             /* 6:EC08 */
#define near_carrier(t, limit) near_thing(t, CARRIER, limit)                            /* 6:EC1D */
#define near_island_centre(t, limit) near_thing(t, THING(0), limit)                     /* 6:EC43 */
#define over_land(t) near_island_centre(t, 2820)                                        /* 6:EC40 */

#endif
