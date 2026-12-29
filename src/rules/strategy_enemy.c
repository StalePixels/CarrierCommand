/* The enemy carrier's decisions: products, distance to the player, the next island, arrival, retreat. */
#define STRATEGY_BANK
#include <string.h>
#include "rules/strategy.h"
#include "rules/objects.h"
#include "panel/panel.h"

#define TEXT_COLLISION 0xB04E
#define TEXT_ISLANDS_LOST 0xE2D5
#define WARNING_BASE_ATTACKED (WARNINGS + 29)

/* Byte 29 of the ship: bits 0 to 3 are a ladder of ranges, 28000, 14000, 7000 and 3500. */
#define LEAVES_ISLAND 0x20

#define NONE 0xFF

/* The caller never keeps the count of the timer, so the original does not come here in a game. */
void enemy_products(thing_t *t)
{
    uint8_t slow = 8 - (ENEMY_COUNT(3) < 8 ? ENEMY_COUNT(3) : 7);

    if (!(t->health & 128))
        slow <<= 1;
    ENEMY_MAKE_TIMER = slow << 8;
    if (rnd() < 50) {
        if (ENEMY_MANTAS < 6)
            ++ENEMY_MANTAS;
    } else if (ENEMY_MISSILES < 20)
        ++ENEMY_MISSILES;
}

/* The level is the number of steps of the ladder, from the lowest, that are set. It changes by one a pass,
 * but from 4 it falls to 2: a fault. */
void range_level(thing_t *t)
{
    static uint8_t level, new_level, mask;
    static uint16_t range;

    for (level = 0, mask = 1, range = 28000; level != 4 && t->group & mask; ++level) {
        mask <<= 1;
        range >>= 1;
    }
    if (level == 4) {
        if (near_carrier(t, 3500)) {
            if (!near_carrier(t, 1000))
                return;
            if (VIEW_TYPE != 1)         /* the player looks from another machine */
                wreck(CARRIER);
            wreck(ENEMY_CARRIER);
            message_last(TEXT_COLLISION);
            return;
        }
        new_level = 2;
        mask = 8;
    } else if (near_carrier(t, range))
        new_level = level + 1;
    else {
        if (!level || near_carrier(t, range << 1))
            return;
        new_level = level - 1;
    }
    t->group = (t->group & ~((mask << 1) - 1)) | ((1 << new_level) - 1);
}

static void count_islands(void)
{
    static uint8_t n;
    island_t *i;

    for (n = 0; n != 4; ++n)
        ENEMY_COUNT(n) = 0;
    for (n = 0; n != 32; ++n) {
        i = ISLAND(n);
        if (i->flags & ISLAND_ENEMY && i->flags & ISLAND_BASE)
            ++ENEMY_COUNT(ISLAND_TYPE(i));
    }
}

static void goal_is(uint8_t island)             /* 6:D06D, with the number */
{
    point_t *goal = POINT_AT(ENEMY_GOAL_POINT);

    ENEMY_GOAL = island;
    place_put(&goal->x, island_place(ISLAND(island)->x));
    place_put(&goal->y, island_place(ISLAND(island)->y));
}

typedef struct {
    uint8_t flags, island;              /* 255: no island */
} choice_t;
#define CHOICE ((choice_t *)AT(ENEMY_CHOICES))

static void choice_is(choice_t *c, uint8_t island)
{
    c->flags = ISLAND(island)->flags;
    c->island = island;
}

/* The islands after or before this one: the next number and the two links. */
static void neighbours(int8_t direction)
{
    uint8_t here = ENEMY_ISLAND, next = here + direction, links;
    int8_t step;
    island_t *i = ISLAND(here);

    memset(CHOICE, NONE, 3 * sizeof(choice_t));
    if (next < 32)
        choice_is(CHOICE, next);
    links = direction > 0 ? i->on : i->back;
    step = (int8_t)(links << 4) >> 4;
    if (step)
        choice_is(CHOICE + 1, here + step);
    step = (int8_t)links >> 4;
    if (step)
        choice_is(CHOICE + 2, here + step);
}

/* One of the three with this owner, in a random order. Island 0 counts only when it comes up first: a fault. */
static uint8_t pick(uint8_t owner)
{
    static const uint8_t orders[9] = { 0, 1, 2, 1, 0, 2, 2, 0, 1 };
    static uint8_t first, n, r;
    choice_t *c;

    r = rnd();
    first = r < 85 ? 6 : r < 171 ? 3 : 0;
    for (n = 0; n != 3; ++n) {
        c = CHOICE + orders[(uint8_t)(first + n)];
        if (c->island != NONE && c->flags & owner && (c->island || !n))
            return c->island;
    }
    return NONE;
}

/* The owners in the order of the wish. Each takes a random number. */
static uint8_t pick_owner(uint8_t first, uint8_t second, uint8_t third)
{
    uint8_t island = pick(first);

    if (island == NONE)
        island = pick(second);
    if (island == NONE)
        island = pick(third);
    return island;
}

static uint8_t next_island(void)
{
    static uint8_t here, n;
    uint8_t island;

    here = ENEMY_ISLAND;
    if (ENEMY_VISITS >= 3) {
        ENEMY_VISITS = 0;
        neighbours(1);
        island = pick_owner(ISLAND_ENEMY, ISLAND_NEUTRAL, ISLAND_PLAYER);
        if (island != NONE)
            return island;
        neighbours(-1);                 /* a fault: it looks back, and does not use the answer */
        pick_owner(ISLAND_ENEMY, ISLAND_NEUTRAL, ISLAND_PLAYER);
        return here;
    }
    if (here != 31) {
        for (n = here; n != 31; ++n) {
            if (ISLAND(n)->flags & ISLAND_ENEMY)
                continue;
            if ((uint8_t)(n - here) < 2)
                return n;
            neighbours(1);
            return pick_owner(ISLAND_PLAYER, ISLAND_ENEMY, ISLAND_NEUTRAL);
        }
        if (!here && ISLAND(0)->flags & ISLAND_ENEMY)
            message_last(TEXT_ISLANDS_LOST);
    }
    neighbours(-1);
    island = pick_owner(ISLAND_PLAYER, ISLAND_NEUTRAL, ISLAND_ENEMY);
    return island == NONE ? here : island;
}

void enemy_chooses(thing_t *t)
{
    count_islands();
    goal_is(next_island());
    t->state = 2;
    t->group |= LEAVES_ISLAND;
}

/* It counts 256 passes for each step of the timer before it takes the island. */
void enemy_arrives(thing_t *t)
{
    island_t *i;

    ++ENEMY_VISITS;
    memcpy(AT(ENEMY_FROM_XY), AT(ENEMY_GOAL_POINT + 1), 6);
    ENEMY_ISLAND = ENEMY_GOAL;
    i = ISLAND(ENEMY_ISLAND);
    if (!ENEMY_ISLAND && !(i->flags & ISLAND_ENEMY))
        warning(WARNING_BASE_ATTACKED);
    t->state = 5;
    if (i->flags & ISLAND_PLAYER)
        t->timer = ISLAND_TYPE(i) == 2 ? 12 : 9;
    else if (i->flags & ISLAND_ENEMY) {
        ENEMY_VISITS = 0;
        t->state = 0;
        t->timer = 2;
    } else
        t->timer = 6;
}

static uint16_t nearest_distance;       /* square of the distance, in island units */

/* 6:E96A. 255 when none is within the limit, and the record is then that of island 31. */
static uint8_t nearest_island(const thing_t *t)
{
    static uint8_t n, found;
    static uint16_t distance;
    int8_t x = (int8_t)(place(&t->x) * 6 >> 16), y = (int8_t)(place(&t->y) * 6 >> 16), dx, dy;
    island_t *i = ISLAND(0);

    found = NONE;
    nearest_distance = 30000;
    for (n = 0; n != 32; ++n, ++i) {
        dx = i->x - x;
        dy = i->y - y;
        distance = (uint16_t)((int16_t)dx * dx) + (uint16_t)((int16_t)dy * dy);
        if (distance <= nearest_distance) {
            nearest_distance = distance;
            found = n;
        }
    }
    ENEMY_NEAREST_AT = ISLANDS_AT + (uint8_t)(found << 3);
    return found;
}

static uint8_t bearing_of_nearest(const thing_t *t)
{
    point_t *at = POINT_AT(NEAREST_POINT);
    island_t *i = (island_t *)AT(ENEMY_NEAREST_AT);

    place_put(&at->x, island_place(i->x));
    place_put(&at->y, island_place(i->y));
    return bearing_to_point(t, at);
}

/* The wanted heading mixes the bearing of the island with the ship's own heading, or even with its wanted speed.
 * The place of the player has no part in it: a fault. */
static void turn_away(thing_t *t)
{
    uint8_t bearing = bearing_of_nearest(t);
    uint8_t *heading = (uint8_t *)&t->heading + 1, mixed = size8(*heading - bearing), wanted;
    int8_t error;

    if (mixed >= 64) {
        mixed = t->b23;
        if (mixed < 40)
            t->b23 = 40;
    }
    wanted = (uint8_t)(((int16_t)(int8_t)mixed + (int8_t)bearing) >> 1) + 128;
    error = wanted - *heading;
    if (size8(error) < 10) {
        t->b23 = 85;
        *heading = wanted;
    } else
        *heading += sign(error) * 8;
}

void enemy_flees(thing_t *t)
{
    uint8_t island;

    if (!(t->speed & 128) && t->speed >= 30)
        ENEMY_DECK_SHUT = 1;
    switch (FLEE_STEP) {
    case 0:
        FLEE_STEP = 1;
        FLEE_ISLAND = nearest_island(t);
        break;
    case 1:
        if (!(t->group & 1) || (!(t->group & 2) && t->health >= 200)) {
            FLEE_STEP = 2;
            break;
        }
        island = nearest_island(t);
        if (island != FLEE_ISLAND)
            FLEE_ISLAND = island;
        else if (nearest_distance > 100)
            FLEE_STEP = 3;
        else
            turn_away(t);
        break;
    case 2:                             /* it does not turn to the goal: a fault, it can leave the map for good */
        island = FLEE_ISLAND + 1;
        goal_is(island == 32 ? 30 : island);
        t->state = 3;
        FLEE_STEP = 0;
        break;
    default:                            /* step 3 has no way out: a fault, the ship keeps its course for good */
        break;
    }
}
