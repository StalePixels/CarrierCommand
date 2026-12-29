/* Rules that the clicks and the things of the world share. In main memory. docs/map.md has the numbers. */
#ifndef HELPERS_H
#define HELPERS_H

#include <stdint.h>
#include "game/state.h"

/* A record for a new thing: the first free one of records 5 to 21. When all are in use, the oldest debris,
 * then the oldest laser bolt, then record 21 whatever it holds. */
thing_t *thing_free(void);

/* The start values of a thing. `value` is the number of the unit, the side, or what the type wants; `island` is
 * for type 20 only. `by` is the thing that makes it: types 15 and 19 write a byte in it, a fault of the original.
 * Place and heading are the caller's. */
void thing_setup(thing_t *t, uint8_t type, uint8_t value, uint8_t island, thing_t *by) CALLEE;

/* May vehicles and drones start and land? If not, a message says why. */
uint8_t carrier_fit(void);

/* The fuel of a vehicle in the hangar changes by `change` units; its stock is the one of the present view. */
void fuel_move(uint8_t *level, int8_t change) CALLEE;

#endif
