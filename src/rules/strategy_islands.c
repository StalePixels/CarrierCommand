/* The islands in a pass: building, production, and material for the enemy. */
#define STRATEGY_BANK
#include "rules/strategy_works.h"

#define ITEM_COSTS 0xC781               /* bank 3: 19 bytes, material for one item */
#define NO_ITEM 0xFF

#define PART_WHOLE 0x80                 /* a part of a base: bits 0 to 3 are its height */
#define PART_GONE 0x40
#define CENTRE_BUILDS 0x10              /* on the control centre: the owner builds here */
#define CENTRE_THIRD 0x20               /* and: the island has a third part */
#define BASE_WHOLE 0x20                 /* on the third part: all parts are complete */

uint8_t build_timer = 1;

/* The player has a high priority item below its goal. */
static uint8_t urgent(void)
{
    static uint8_t item;

    for (item = 0; item != ITEMS; ++item)
        if (LISTED(PRIORITY, item) == 2
            && (uint8_t)(LISTED(IN_PRODUCTION, item) + LISTED(STOCKPILE, item)) < LISTED(PRODUCTION, item))
            return 1;
    return 0;
}

static void lower(uint8_t *part)
{
    if (*part & PART_GONE)
        return;
    if (!(*part & 15))
        *part |= PART_GONE;
    else if (*part & PART_WHOLE)
        *part &= ~PART_WHOLE;
    else
        --*part;
}

/* One step up. 0: the part was complete before. The step that completes a part of the near island
 * also mends its object. */
static uint8_t raise(island_t *i, uint8_t island, uint8_t n)
{
    uint8_t *part = i->part + n;

    if (*part & PART_WHOLE)
        return 0;
    if ((*part & 15) == 15) {
        *part |= PART_WHOLE;
        if (island == NEAR_ISLAND) {
            if (n == 2)
                THING(0)->health = 30;
            else
                THING(2 + n)->health = 200;
        }
    } else if (*part & PART_GONE)
        *part &= ~PART_GONE;
    else
        ++*part;
    return 1;
}

static void fall_down(island_t *i, works_t *w)
{
    uint8_t all;

    w->state = 0;
    lower(i->part);
    lower(i->part + 1);
    all = i->part[0] & i->part[1];
    if (i->part[0] & CENTRE_THIRD) {
        lower(i->part + 2);
        all &= i->part[2];
    }
    if (all & PART_GONE)
        i->flags &= ~ISLAND_BASE;
}

/* All parts are complete: the works of the player start. Not those of a defence island. */
static void open_works(island_t *i, works_t *w)
{
    uint8_t type = ISLAND_TYPE(i);

    i->part[2] |= BASE_WHOLE;
    if (!(i->flags & ISLAND_PLAYER))
        return;
    w->goods &= ~GOODS_RESOURCE;
    w->state &= ~WORKS_ON;
    if (type == 1)
        return;
    if (type == 2)
        w->goods |= GOODS_RESOURCE;
    w->state |= WORKS_ON;
}

static void build_up(island_t *i, works_t *w, uint8_t island)
{
    if (w->state & WORKS_NEEDS)
        return;
    if (raise(i, island, 0) || raise(i, island, 1)
        || (i->part[0] & CENTRE_THIRD && raise(i, island, 2))) {
        if (i->flags & ISLAND_PLAYER)
            BUILDING = 1;
        w->stock -= 4;
        if ((w->stock & MATERIAL) < 20)
            w->state |= WORKS_NEEDS;
    } else
        open_works(i, w);
}

static void build(void)
{
    static uint8_t island, left;        /* islands of the player that can still build in this update */
    island_t *i;
    works_t *w;

    if (--build_timer)
        return;
    build_timer = 15;
    BUILDING = 0;
    left = urgent() ? 0 : 8;
    for (island = 0; island != 32; ++island) {
        i = ISLAND(island);
        if (!(i->flags & ISLAND_BASE) || i->part[2] & BASE_WHOLE)
            continue;
        w = WORKS(island);
        if (i->flags & ISLAND_PLAYER ? !(i->part[0] & CENTRE_BUILDS) : !(i->flags & ISLAND_ENEMY)) {
            fall_down(i, w);
            continue;
        }
        if (i->flags & ISLAND_PLAYER) {
            if (!left)
                continue;
            --left;                     /* an island that lacks material uses up a place too */
        }
        build_up(i, w, island);
    }
}

/* The next item below its goal, of the highest priority that has one. The search goes down from the last choice. */
static uint8_t choose_item(void)
{
    static uint8_t item, left;
    static int8_t priority;

    for (priority = 2; priority >= 0; --priority) {
        item = CHOICE_ITEM;
        for (left = ITEMS; left; --left) {
            item = (item ? item : ITEMS) - 1;
            if (LISTED(PRIORITY, item) == (uint8_t)priority
                && (uint8_t)(LISTED(IN_PRODUCTION, item) + LISTED(STOCKPILE, item)) < LISTED(PRODUCTION, item)) {
                CHOICE_ITEM = item;
                CHOICE_WANTED = PRODUCTION + item;
                CHOICE_PRIORITY = PRIORITY + item;
                CHOICE_MAKING = IN_PRODUCTION + item;
                CHOICE_STOCK = STOCKPILE + item;
                return item;
            }
        }
    }
    return NO_ITEM;
}

/* The first free place of three takes the code. The third makes them goods to fetch. */
static void pack(works_t *w, uint8_t code)
{
    if (!(w->goods & 0x1F))
        w->goods = code;
    else if (!(w->goods & 0x20) && !(w->more & 0xF0)) {
        if (code & 16)
            w->goods |= 0x20;
        w->more = code << 4;
    } else {
        w->state |= WORKS_FULL;
        w->more |= code & 15;
        if (code & 16)
            w->goods |= 0x40;
    }
}

static void store(works_t *w, uint8_t island, uint8_t item)
{
    if (island == STOCKPILE_ISLAND) {
        if (LISTED(STOCKPILE, item) < STOCK_FULL)
            ++LISTED(STOCKPILE, item);
    } else {
        ++LISTED(IN_PRODUCTION, item);
        pack(w, item + 1);
    }
}

static void factory_makes(works_t *w, uint8_t island)
{
    uint8_t item, cost;

    w->state += 30;
    if (w->state & (WORKS_FULL | WORKS_NEEDS))
        return;
    item = choose_item();
    if (item == NO_ITEM) {
        if (island != STOCKPILE_ISLAND && w->goods)
            w->state |= WORKS_FULL;
        return;
    }
    cost = table8(PAGE_ORIG_3, ITEM_COSTS + item);
    if (cost > (w->stock & MATERIAL)) {
        w->state |= WORKS_NEEDS;
        return;
    }
    w->stock -= cost;
    if ((w->stock & MATERIAL) < 15)
        w->state |= WORKS_NEEDS;
    store(w, island, item);
}

static void home_makes(works_t *w)
{
    uint8_t item;

    w->state += 6;
    if ((w->stock & MATERIAL) + 5 < 63) {
        w->stock += 5;
        if ((w->stock & MATERIAL) < 40)
            return;
    }
    if (rnd() >= 10) {
        w->state |= WORKS_FULL;
        return;
    }
    if (w->goods & 0x40 || w->more & 15)
        return;
    item = choose_item();
    if (item == NO_ITEM) {
        w->state |= WORKS_FULL;
        return;
    }
    w->stock -= table8(PAGE_ORIG_3, ITEM_COSTS + item);
    store(w, 0, item);
}

static void produce(void)
{
    static uint8_t left, island;
    works_t *w;

    for (left = 12; left; --left) {
        island = ++PRODUCTION_ISLAND & 31;
        w = WORKS(island);
        if (!(ISLAND(island)->flags & ISLAND_PLAYER) || !(w->state & WORKS_ON))
            continue;
        if (w->state & 31)
            --w->state;
        else if (!island)
            home_makes(w);
        else if (w->goods & GOODS_RESOURCE) {
            w->state += 3;
            if ((w->stock & MATERIAL) + 5 < 63)
                w->stock += 5;
            if ((w->stock & MATERIAL) >= 50)
                w->state |= WORKS_FULL;
        } else
            factory_makes(w, island);
    }
}

/* The next island of the enemy that needs material gets it from nowhere, the sooner the more resource islands it has. */
static void enemy_material(void)
{
    static uint8_t left, island;
    works_t *w;
    island_t *i;

    if (--ENEMY_MATERIAL_TIMER)
        return;
    ENEMY_MATERIAL_TIMER = 5;
    if (--ENEMY_MATERIAL_COUNT)
        return;
    ENEMY_MATERIAL_COUNT = (uint8_t)((31 - ENEMY_COUNT(2)) << 2) + 100;
    island = ENEMY_MATERIAL_ISLAND;
    for (left = 32; left; --left) {
        w = WORKS(island);
        i = ISLAND(island);
        island = (island + 1) & 31;
        if (!(i->flags & ISLAND_ENEMY))
            continue;
        w->state &= ~WORKS_FULL;
        if (!(w->state & WORKS_NEEDS))
            continue;
        w->state &= ~WORKS_NEEDS;
        w->stock |= MATERIAL;
        ENEMY_MATERIAL_ISLAND = island;
        return;
    }
}

void islands_pass(void)
{
    build();
    if (!BUILDING)
        produce();
    enemy_material();
    if (ISLAND(0)->flags & ISLAND_ENEMY)
        return;
    supply_pass();
    supply_dispatch();
}

uint8_t friendly_islands(void)
{
    static uint8_t island, count;

    count = 0;
    for (island = 0; island != 32; ++island)
        count += ISLAND(island)->flags & ISLAND_PLAYER;
    return count;
}
