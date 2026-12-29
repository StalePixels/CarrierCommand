/* The records of the islands' works and of the supply drones, for the files of the strategy. */
#ifndef STRATEGY_WORKS_H
#define STRATEGY_WORKS_H

#include "rules/strategy.h"

typedef struct {
    uint8_t state;              /* bits 0 to 4 passes to the next product, and WORKS_ */
    uint8_t stock;              /* bits 0 to 5 material, and CALLED_ */
    uint8_t goods, more;        /* three codes of 5 bits, 0 none; bit 7 of goods: a resource island */
} works_t;
#define WORKS(n) ((works_t *)AT(WORKS_AT + ((n) << 2)))
#define WORKS_ON 0x80
#define WORKS_FULL 0x40                 /* goods, or material, to fetch */
#define WORKS_NEEDS 0x20                /* needs material */
#define CALLED_FETCH 0x80               /* a drone comes to fetch */
#define CALLED_BRING 0x40               /* material is on its way */
#define GOODS_RESOURCE 0x80
#define MATERIAL 0x3F

typedef struct {
    uint8_t at;                 /* bits 0 to 4 island, and DRONE_ */
    uint8_t goal;               /* bits 0 to 4 island, and GOAL_ */
    uint8_t load, more;         /* goods as in works_t, or material */
} supply_t;
#define SUPPLY(n) ((supply_t *)AT(SUPPLY_AT + ((n) << 2)))
#define DRONE_BUSY 0x80
#define DRONE_WAITS 0x40
#define DRONE_EMPTY 0x20
#define GOAL_WAIT 0xC0                  /* turns to wait: 1, 2, 3, and 0 is four */
#define GOAL_TURN 0x40
#define GOAL_STOCKPILE 0x20             /* the stockpile island, wherever it is by then */
#define LOAD_MATERIAL 0x80

#define STOCK_FULL 99
#define LISTED(list, item) U8((list) + (item))

void supply_pass(void);         /* 3:CBEB, one drone each third pass */
void supply_dispatch(void);     /* 3:CED4, one island a pass */

#endif
