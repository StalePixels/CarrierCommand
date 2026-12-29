/* The start of a game. The start state is in the player's file, at the state's own addresses in bank 2.
 * State below 0xB800 is not reset. */
#define STRATEGY_BANK
#include <string.h>
#include "rules/strategy.h"
#include "draw/draw.h"

#define KEPT_AT 0xB800
#define KEPT_LENGTH 0x0800

#define TYPE_BITS(type) ((type) << 5)

void start_strategic(void)
{
    orig_map(PAGE_ORIG_2);
    memcpy(AT(KEPT_AT), ORIG(KEPT_AT), KEPT_LENGTH);
}

/* Gives an island with no base to an owner, with a complete base of a random type. */
static void settle(uint8_t island, uint8_t owner)
{
    island_t *i = ISLAND(island);
    uint8_t type, r;

    if (i->flags & ISLAND_BASE)
        return;
    r = rnd();
    type = r & 3;
    if (!type)
        type = r < 0xAA ? 3 : 2;
    i->flags = (i->flags & 0x18) | TYPE_BITS(type) | ISLAND_BASE | owner;
    i->part[0] = (i->part[0] & 0x20) | 0x9F;
    i->part[1] = 0x9F;
    i->part[2] = 0xBF;
}

/* Off the first island of the enemy, on a course towards it. */
static void place_carrier(uint8_t island)
{
    island_t *i = ISLAND(island);
    point_t *order = POINT_AT(ORDER_CARRIER);
    int32_t x = island_place(i->x) - 7000, y;
    uint8_t south = rnd() & 0x80;

    place_put(&order->x, x);
    place_put(&CARRIER->x, x - 18000);
    y = island_place(i->y) + (south ? -3000 : 3000);
    place_put(&order->y, y);
    place_put(&CARRIER->y, y + (south ? -9000 : 9000));
    *((uint8_t *)&CARRIER->heading + 1) = south ? 0x2B : 0x55;
    order->order = 2;
    memcpy(AT(CARRIER_MARK_POINT + 1), &order->x, 6);
    CARRIER_MARK = 1;
}

static void place_enemy(uint8_t island)
{
    island_t *i = ISLAND(island);
    thing_t *enemy = ENEMY_CARRIER;

    place_put(&enemy->x, island_place(i->x) - 6000);
    place_put(&enemy->y, island_place(i->y));
    memcpy(AT(ENEMY_FROM_XY), &enemy->x, 3);
    memcpy(AT(ENEMY_FROM_XY + 3), &enemy->y, 3);
    *((uint8_t *)&enemy->heading + 1) = rnd() & 0x80;
}

void start_action(void)
{
    static uint8_t last, n;             /* the last island of the player */
    uint8_t *works, type;

    start_strategic();
    last = (rnd() & 3) + 13;
    STOCKPILE_ISLAND = last;
    STOCKPILE_AT = ISLANDS_AT + (last << 3);
    for (n = 0; n <= last; ++n)
        settle(n, ISLAND_PLAYER);
    for (; n < 32; ++n)
        settle(n, ISLAND_ENEMY);
    n = last + 1;
    ISLAND(n)->flags = (ISLAND(n)->flags & 0x9F) | ISLAND_BASE | TYPE_BITS(1);
    NEAR_ISLAND = n;
    NEAR_ISLAND_AT = ISLANDS_AT + (n << 3);
    place_carrier(n);
    CARRIER->side |= 0x60;              /* the autopilot has the wheel and the engine */
    CARRIER->speed = 40;
    ENEMY_ISLAND = (rnd() & 1) + 2 + last;
    place_enemy(ENEMY_ISLAND);
    ENEMY_VISITS = (rnd() & 1) + 1;
    for (n = 0; n < 16 * 4; n += 4)
        U8(SUPPLY_AT + n) = rnd() & 15;
    for (n = 1; n <= last; ++n) {
        works = AT(WORKS_AT + (n << 2));
        type = ISLAND_TYPE(ISLAND(n));
        works[2] &= 0x7F;
        works[0] &= 0x7F;
        if (type == 1)
            continue;
        if (type == 2)
            works[2] |= 0x80;
        works[0] |= 0x80;
    }
}
