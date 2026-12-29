/* The supply drones: they bring material to the islands that need it, and goods to the stockpile. */
#define STRATEGY_BANK
#include "rules/strategy_works.h"

#define NOBODY 0xFF

static supply_t *drone;                 /* the one that moves */
static works_t *works;                  /* of the island where it is */

static void drone_free(void)
{
    drone->load = drone->more = 0;
    drone->goal = (drone->goal & ~GOAL_STOCKPILE) | GOAL_TURN;
    drone->at = (drone->at | DRONE_EMPTY | DRONE_WAITS) & ~DRONE_BUSY;
}

/* One item of the load. Lost items come off the count of production only. */
static void take_item(uint8_t code, uint8_t lost)
{
    if (!code)
        return;
    --code;
    --LISTED(IN_PRODUCTION, code);
    if (!lost && LISTED(STOCKPILE, code) < STOCK_FULL)
        ++LISTED(STOCKPILE, code);
}

static void unload_goods(uint8_t lost)
{
    uint8_t load = drone->load, more = drone->more;

    take_item(load & 31, lost);
    take_item(more >> 4 | (load & 0x20 ? 16 : 0), lost);
    take_item((more & 15) | (load & 0x40 ? 16 : 0), lost);
    drone_free();
}

static void unload_material(void)
{
    uint8_t sum;

    if (!(works->state & WORKS_NEEDS)) {
        drone->at |= DRONE_WAITS;
        return;
    }
    sum = (drone->load & MATERIAL) + (works->stock & MATERIAL);
    if (sum > MATERIAL)
        sum = MATERIAL;
    works->stock = (works->stock & CALLED_FETCH) | sum;
    if (sum >= 20)
        works->state &= ~WORKS_NEEDS;
    drone_free();
}

static void load_material(void)
{
    drone->load = (works->stock & MATERIAL) | LOAD_MATERIAL;
    works->stock &= ~(MATERIAL | CALLED_FETCH);
    works->state &= ~WORKS_FULL;
    drone->at = (drone->at & ~DRONE_EMPTY) | DRONE_WAITS;
}

static void load_goods(void)
{
    drone->load = works->goods;
    drone->more = works->more;
    works->goods = works->more = 0;
    works->state &= ~WORKS_FULL;
    works->stock &= ~CALLED_FETCH;
    drone->goal |= GOAL_STOCKPILE;
    drone->at &= ~(DRONE_EMPTY | DRONE_WAITS);
}

/* There is nothing to do here. The order goes, and the drone waits. With goods it goes on. */
static void cancel_order(void)
{
    if (drone->at & DRONE_EMPTY) {
        works->stock &= ~CALLED_FETCH;
        works->state &= ~WORKS_FULL;
    } else if (drone->load & LOAD_MATERIAL) {
        works->stock &= ~CALLED_BRING;
        works->state &= ~WORKS_NEEDS;
    } else {
        drone->at &= ~DRONE_WAITS;
        return;
    }
    drone->at |= DRONE_WAITS;
}

static void load_at_home(void)
{
    uint8_t goods = works->goods & 0x7F;

    if ((works->stock & MATERIAL) < 40) {
        if (goods)
            load_goods();
        else
            cancel_order();
    } else if (!goods)
        load_material();
    else {
        if (rnd() < 40)
            load_goods();
        else
            load_material();
        works->state |= WORKS_FULL;
    }
}

static void arrive(uint8_t island)
{
    island_t *i = ISLAND(island);
    uint8_t type = ISLAND_TYPE(i);

    works = WORKS(island);
    if (!(i->flags & ISLAND_BASE)) {
        cancel_order();
        return;
    }
    if (!(i->flags & ISLAND_PLAYER)) {
        cancel_order();
        if (i->flags & ISLAND_ENEMY && !(drone->at & DRONE_EMPTY)) {
            if (drone->load & LOAD_MATERIAL)
                drone_free();
            else
                unload_goods(1);
        }
        return;
    }
    if (!(drone->at & DRONE_EMPTY)) {
        if (drone->load & LOAD_MATERIAL)
            unload_material();
        else if (drone->goal & GOAL_STOCKPILE)
            unload_goods(0);
    } else if (type == 1)
        cancel_order();
    else if (!(works->state & WORKS_FULL))
        drone->at |= DRONE_WAITS;
    else if (type == 2)
        load_material();
    else if (type == 3)
        load_goods();
    else
        load_at_home();
}

static void go_to(uint8_t island)
{
    drone->at = (drone->at & ~31) | island;
}

/* Along a link in the direction of the goal. A link can be 0, and it can lead past the goal. */
static void travel(uint8_t here, uint8_t goal)
{
    island_t *i = ISLAND(here);
    uint8_t links = goal > here ? i->on : i->back, next, turns = 1;

    if (rnd() & 1)
        links <<= 4;
    next = here + ((int8_t)links >> 4);
    if (next == goal) {
        go_to(goal);
        return;                         /* with no wait set, which is a wait of four turns */
    }
    go_to(next);
    if (i->flags & ISLAND_ENEMY)
        ++turns;
    if (ISLAND(next)->flags & ISLAND_ENEMY)
        ++turns;
    drone->goal |= turns << 6;
}

void supply_pass(void)
{
    uint8_t here, goal;

    if (--SUPPLY_WAIT)
        return;
    SUPPLY_WAIT = 3;
    SUPPLY_DRONE = (SUPPLY_DRONE + 1) & 15;
    drone = SUPPLY(SUPPLY_DRONE);
    if (!(drone->at & DRONE_BUSY) || drone->at & DRONE_WAITS)
        return;
    drone->goal -= GOAL_TURN;
    if (drone->goal & GOAL_WAIT)
        return;
    here = drone->at & 31;
    goal = drone->goal & GOAL_STOCKPILE ? STOCKPILE_ISLAND : drone->goal & 31;
    if (goal == here)
        arrive(here);
    else if (goal == here + 1 || here == goal + 1)
        go_to(goal);
    else
        travel(here, goal);
}

/* The drone with these bits set and clear, nearest by the number of its island. */
static supply_t *nearest(uint8_t island, uint8_t mask, uint8_t bits)
{
    static uint8_t n, best, away;
    supply_t *s, *found = 0;

    best = NOBODY;
    for (n = 0, s = SUPPLY(0); n != 16; ++n, ++s) {
        if ((s->at & mask) != bits)
            continue;
        if (mask & DRONE_BUSY && bits && !(s->load & LOAD_MATERIAL))
            continue;
        away = s->at & 31;
        away = away < island ? island - away : away - island;
        if (away < best) {
            best = away;
            found = s;
        }
    }
    return found;
}
#define nearest_free(island) nearest(island, DRONE_BUSY, 0)
#define nearest_empty(island) nearest(island, DRONE_WAITS | DRONE_EMPTY, DRONE_WAITS | DRONE_EMPTY)
#define nearest_loaded(island) \
    nearest(island, DRONE_BUSY | DRONE_WAITS | DRONE_EMPTY, DRONE_BUSY | DRONE_WAITS)

static void bring(works_t *w, uint8_t island)
{
    supply_t *s = nearest_loaded(island);

    if (!s)
        return;
    w->stock |= CALLED_BRING;
    s->at &= ~DRONE_WAITS;
    s->goal = island | GOAL_TURN;
}

/* A drone that has material throws it away. */
static void fetch(works_t *w, uint8_t island)
{
    supply_t *s = nearest_free(island);

    if (!s)
        s = nearest_empty(island);
    if (!s)
        s = nearest_loaded(island);
    if (!s)
        return;
    w->stock |= CALLED_FETCH;
    s->at = (s->at | DRONE_BUSY | DRONE_EMPTY) & ~DRONE_WAITS;
    s->goal = island | GOAL_TURN;
    s->load = s->more = 0;
}

void supply_dispatch(void)
{
    static uint8_t island, wanted, open;
    works_t *w;

    island = (DISPATCH_ISLAND + 1) & 31;
    DISPATCH_ISLAND = island;
    if (ISLAND(island)->flags & ISLAND_ENEMY)
        return;
    w = WORKS(island);
    wanted = (w->state & (WORKS_FULL | WORKS_NEEDS)) << 1;      /* now with the bits of CALLED_ */
    if (!wanted)
        return;
    open = (w->stock & (CALLED_FETCH | CALLED_BRING)) ^ wanted;
    if (!open)
        return;
    if (open == (CALLED_FETCH | CALLED_BRING))
        open = rnd() & 1 ? CALLED_FETCH : CALLED_BRING;
    if (open == CALLED_FETCH)
        fetch(w, island);
    else
        bring(w, island);
}
