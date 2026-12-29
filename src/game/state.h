/* The state of the game. It is one block at 0xB700 to 0xBFFF, with the layout and the addresses
 * of the original, so an address in docs/map.md is an address here, and a pointer in the state
 * needs no change. A saved game is 0xB800 to 0xBFFF. The start values come from the player's file.
 *
 * On the host (tests), the same addresses are places in mem[]. */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>

#define STATE_AT 0xB700
#define STATE_LENGTH 0x0900

#ifdef HOST
#define PACKED __attribute__((packed))
extern uint8_t mem[65536];
#define AT(a) (mem + (uint16_t)(a))
#define FASTCALL
#define CALLEE
#else
#define PACKED
#define AT(a) ((uint8_t *)(a))
#define FASTCALL __z88dk_fastcall
#define CALLEE __z88dk_callee
#endif
#define U8(a) (*(uint8_t *)AT(a))
#define S8(a) (*(int8_t *)AT(a))
#define U16(a) (*(uint16_t *)AT(a))
#define S16(a) (*(int16_t *)AT(a))

/* A signed place of 24 bits. */
typedef struct {
    uint8_t low;
    int16_t high;               /* place >> 8 */
} PACKED place_t;

/* A thing in the world: 24 records from 0xBD00 (docs/map.md has the fields by type). */
typedef struct {
    uint8_t flags;              /* 0 */
    place_t x;                  /* 1, to the east */
    int16_t height;             /* 4 */
    place_t y;                  /* 6, to the north */
    int8_t pitch;               /* 9, positive: nose down */
    uint16_t heading;           /* 10, 65536 is a full turn, 0 is north */
    int8_t turn;                /* 12, or roll. Positive: to the left */
    uint8_t type;               /* 13 */
    uint8_t range;              /* 14 */
    int16_t seen_x, seen_y, seen_z; /* 15, from the eye */
    int8_t speed;               /* 21 */
    uint8_t b22, b23, fuel;     /* 22 */
    uint8_t side;               /* 25 */
    uint8_t state, timer, fuel_timer, group, health, target_type;   /* 26 */
} PACKED thing_t;

#define THINGS_AT 0xBD00
#define THINGS 24
#define THING(n) ((thing_t *)AT(THINGS_AT + 32 * (n)))
#define EYE ((thing_t *)AT(0xB723))     /* 14 bytes only */

#endif
