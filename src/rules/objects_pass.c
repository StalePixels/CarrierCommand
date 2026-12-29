/* One step of all things: the order, the island, the player's carrier. */
#include "rules/objects_in.h"

#define TEXT_AGROUND 0xE1C6
#define TEXT_DAMAGE 0xE1D1
#define TEXT_NO_FUEL 0xE1DE
#define TEXT_LOW_FUEL 0xE1B6
#define TEXT_ARRIVED 0xE1BC
#define TEXT_AFLOAT 0xDCF9
#define WARN_FUEL 0xBB26

#define SHORE 20                        /* high byte of the distance to the island where the carrier runs aground */

/* 1: t is within 16 signed bits of the island at record 0. Then `away` is the larger distance / 256. */
static uint8_t away;

static uint8_t island_near(void)
{
    static int32_t dx, dy;
    static uint8_t a, b;

    dx = place(&THING(0)->x) - place(&CARRIER->x);
    if (dx != (int16_t)dx)
        return 0;
    dy = place(&THING(0)->y) - place(&CARRIER->y);
    if (dy != (int16_t)dy)
        return 0;
    a = size8((int8_t)((uint16_t)dx >> 8));
    b = size8((int8_t)((uint16_t)dy >> 8));
    away = a > b ? a : b;
    return 1;
}

static uint16_t square(int8_t v)
{
    static uint8_t size;

    size = size8(v);
    return (uint16_t)size * size;
}

/* The last of the nearest ones. The differences are of 8 bits. */
static uint8_t nearest_island(uint8_t x, uint8_t y)
{
    const uint8_t *island = AT(ISLANDS_AT);
    static uint16_t best, d;
    static uint8_t n, found;

    best = 30000;
    found = 31;
    for (n = 0; n != 32; ++n, island += 8) {
        d = square((int8_t)(island[0] - x));
        if (d > best)
            continue;
        d += square((int8_t)(island[1] - y));
        if (d <= best) {
            best = d;
            found = n;
        }
    }
    return found;
}

/* A place in island units. */
static uint8_t to_units(const place_t *p)
{
    return (uint8_t)((place(p) * 6) >> 16);
}

static void place_beside(place_t *to, const place_t *from, int16_t by)
{
    place_put(to, place(from) + by);
}

/* The island that is the nearest one comes into records 0, 2 and 3, and what stood on the last one goes. */
static void find_island(thing_t *t)
{
    static uint8_t n, kind;
    uint8_t *island;
    thing_t *p;

    n = nearest_island(to_units(&CARRIER->x), to_units(&CARRIER->y));
    other = CARRIER;
    island = AT(ISLANDS_AT + (uint8_t)(n << 3));
    ENEMY_NEAREST_AT = ADDRESS(island);
    NEAR_ISLAND_AT = ADDRESS(island);
    place_put((place_t *)AT(0xB95E), island_place((int8_t)island[0]));
    if (place((place_t *)AT(0xB95E)) - place(&CARRIER->x) != (int16_t)(place((place_t *)AT(0xB95E)) - place(&CARRIER->x)))
        return;
    place_put((place_t *)AT(0xB963), island_place((int8_t)island[1]));
    if (place((place_t *)AT(0xB963)) - place(&CARRIER->y) != (int16_t)(place((place_t *)AT(0xB963)) - place(&CARRIER->y)))
        return;
    NEAR_ISLAND = n;
    t->x = *(place_t *)AT(0xB95E);
    t->height = S16(0xB961);
    t->y = *(place_t *)AT(0xB963);
    t->state = 0;
    p = THING(5);
    for (n = THINGS - 5; n; --n, ++p)
        if (p->flags & OF_ISLAND || p->type == TURRET)
            p->flags = 0;
    COMMAND_CENTRE->flags |= GONE;
    BUILDING_2->flags |= GONE;
    p = thing_free();
    if (island[2] & 8) {
        p->flags = ALIVE | OF_ISLAND;
        p->type = VOLCANO;
        place_beside(&p->x, &t->x, -1400);
        place_beside(&p->y, &t->y, -1400);
    }
    place_beside(&COMMAND_CENTRE->x, &t->x, -1400);
    BUILDING_2->y = t->y;
    place_beside(&BUILDING_2->x, &t->x, 1400);
    place_beside(&COMMAND_CENTRE->y, &t->y, 1400);
    other = (thing_t *)island;
    if (!(island[2] & ISLAND_BASE))
        return;
    kind = island[2] >> 5 & 3;
    if (kind) {
        BUILDING_2->flags &= ~GONE;
        BUILDING_2->type = kind + 3;
        if (island[4] & LEVEL_FULL) {
            BUILDING_2->health = 200;
            if (kind == 1)
                BUILDING_2->speed = 6;  /* fighters */
        }
    }
    COMMAND_CENTRE->flags &= ~GONE;
    if (island[3] & LEVEL_FULL)
        COMMAND_CENTRE->health = 200;
    if (island[5] & COMPLETE)
        turrets_rise(NEAR_ISLAND);
}

static void island(thing_t *t)
{
    static int8_t back;
    thing_t *ship = CARRIER;

    if (t->state) {
        find_island(t);
        return;
    }
    other = ship;
    if (!island_near()) {
        t->state = 1;
        return;
    }
    if (away > SHORE) {
        away -= SHORE;
        ISLAND_DISTANCE = away > 31 ? 31 : away;
        return;
    }
    if (away < SHORE) {                 /* on the land already: it goes back */
        if (ship->timer >= 40)
            return;
        ship->speed = -ship->speed;
        WANTED(ship) = ship->speed;
        ship->timer = 70;
        return;
    }
    ISLAND_DISTANCE = 0;
    if (ship->state == 1)
        return;
    SOUND_SCRAPE = 35;
    message(TEXT_AGROUND);
    ship->state = 1;
    ship->timer = 40;
    ship->turn = 0;
    autopilot_on(ship);
    if (PAGE == 5)
        lights_steering(ship->side);
    back = sign(ship->speed);
    WANTED(ship) = -8 * back;
    ship->speed = 0;
    if (CONDITION(0) < 35) {
        message_last(TEXT_DAMAGE);
        CONDITION(0) = 0;
    } else
        CONDITION(0) -= 35;
}

/* --- the player's carrier ---------------------------------------------- */

static void burn_oil(const thing_t *t)
{
    static uint8_t use, turn;
    static uint16_t oil;

    if (--fuel_wait)
        return;
    fuel_wait = 5;
    if (!t->speed && !t->turn)
        return;
    use = size8(t->speed);
    turn = size8(t->turn) << 1;
    if (use < turn)
        use = turn;
    use = (use >> 3 & 7) + 1;
    if (TIME_LAPSE)
        use <<= 1;
    oil = (uint16_t)CARRIER_FUEL << 8 | CARRIER_FUEL_PART;
    if (oil < use) {
        if (!oil)
            return;
        message(TEXT_NO_FUEL);
        oil = 0;
    } else
        oil -= use;
    CARRIER_FUEL_PART = (uint8_t)oil;
    use = oil >> 8;
    CARRIER_FUEL = use;
    if (FUEL_MESSAGE & 1) {
        if (use >= 20)
            FUEL_MESSAGE &= ~1;
    } else if (use < 10) {
        FUEL_MESSAGE |= 1;
        message(TEXT_LOW_FUEL);
    }
}

static void carrier_goes_to(thing_t *t)
{
    point_t *order = POINT_AT(ORDER_CARRIER);
    static int8_t error;

    if (order->order != 2) {
        WANTED(t) = 0;
        return;
    }
    if (near_point(t, order, 300)) {
        order->order = 1;
        t->side &= ~BUSY;
        message(TEXT_ARRIVED);
    }
    error = (int8_t)(bearing_to_point(t, order) - HEAD(t));
    if (size8(error) < 10)
        WANTED(t) = CARRIER_SPEED_ORDER;
    if (!(t->side & HOLDS)) {
        if (size8(error) < 5)
            return;
        t->side |= HOLDS;
    }
    error = sign(error);
    if (!error)
        t->side &= ~HOLDS;
    HEAD(t) += error;
}

static void carrier_sails(thing_t *t)
{
    static uint8_t limit;

    carrier_repair();
    limit = CONDITION(6) >> 1;
    if (limit > 47)
        limit = 47;
    if (DRONES_OUT && limit > 25)
        limit = 25;
    speed_limit(t, limit);
    if (!CARRIER_FUEL && !CARRIER_FUEL_PART)
        WANTED(t) = 0;
    gain_speed(t);
    step(t);
    if (TIME_LAPSE && !near_island_centre(t, 6000))
        step(t);
    LASER_HEADING -= (int16_t)TURRET_TURN << 5;
    if (LAUNCH_FOLLOW)
        return;
    if (PAGE == 18)
        limit = 0x80;
    else if (PAGE == 23)
        limit = 0;
    else
        return;
    LAUNCH_ANGLE += sign((int8_t)(limit - LAUNCH_ANGLE));
}

static void carrier(thing_t *t)
{
    thing_t *new;

    if (t->side & 1) {
        enemy_carrier(t);
        return;
    }
    burn_oil(t);
    if (CARRIER_FUEL < 5)
        warning(WARN_FUEL);
    if (DRONE_LAUNCH) {
        DRONE_LAUNCH = 0;
        new = THING(23);
        if (new->flags & ALIVE)
            new = THING(22);
        if (DRONE == 1)
            U16(0xB96B) = ADDRESS(new);
        else
            U16(0xB96D) = ADDRESS(new);
        thing_setup(new, DRONE == 1 ? DRONE_1 : DRONE_2, DRONE, 0, t);
        other = new;
    }
    if (t->state) {
        carrier_sails(t);
        if (!--t->timer) {
            t->state = 0;
            WANTED(t) = 0;
            t->side &= ~BUSY;
            U8(ORDER_CARRIER) = 1;
            message(TEXT_AFLOAT);
        }
        return;
    }
    if (t->side & AUTOPILOT)
        carrier_goes_to(t);
    carrier_sails(t);
}

/* The door of the dock: bit 7 counts down. */
static void door(void)
{
    static uint8_t v;

    v = DOCK_DOOR;
    if (v & 0x80) {
        if (v & 15)
            DOCK_DOOR = ((v & 15) - 1) | 0x80;
    } else if ((v + 1) & 15)
        DOCK_DOOR = (v + 1) & 15;
}

/* The mountain. `other` follows what it does: its new smoke, or the island's record. */
static void smokes(thing_t *t)
{
    thing_t *smoke = thing_free();

    volcano(t);
    other = smoke->flags & ALIVE && smoke->height == 768 && smoke->b22 == 127 ? smoke : (thing_t *)AT(NEAR_ISLAND_AT);
}

static void all_things(void)
{
    static uint8_t number;
    thing_t *t = THING(0);

    for (number = 0; number != THINGS; ++number, ++t) {
        if (!(t->flags & ALIVE))
            continue;
        switch (t->type) {
        case 0: island(t); break;
        case CARRIER_TYPE: carrier(t); break;
        case VOLCANO: smokes(t); break;
        case DEFENCE: defence_building(); break;
        case DEBRIS: debris(t); break;
        case DRONE_1:
        case DRONE_2: drone(t); break;
        case MANTA: manta(t); break;
        case ENEMY_MANTA: enemy_manta(t); break;
        case WALRUS: walrus(t); break;
        case LASER: laser(t, number); break;
        case TURRET: turret(t); break;
        case MISSILE: missile(t, number); break;
        case BOMB: bomb(t); break;
        case VIRUS: virus(t); break;
        case POD: pod(t); break;
        case FIGHTER: fighter(t); break;
        }
        if (t->flags & ALIVE)
            collide(t, number);
    }
    door();
    islands_pass();
    hangar_repair();
    if (FLASH)
        FLASH = (FLASH + 1) & 3;
}

void objects_pass(void)
{
    static uint8_t left;

    /* the counter keeps its value until all extra steps are done */
    for (left = TIME_LAPSE; left; --left)
        all_things();
    TIME_LAPSE = 0;
    all_things();
}

/* --- the camera -------------------------------------------------------- */

uint8_t camera(void)
{
    static uint8_t state;

    if (SUB_PAGE && PAGE != 18 && PAGE != 23)
        return CAMERA_NONE;
    NOISE_PICTURE = 0;
    look_added = 0;
    EYE_WRITTEN = 0;
    VIEW_READY = 0;
    if (VEHICLE_LIVE) {
        eye_from_live();
        state = EYE_THING->type;
        if (state == CARRIER_TYPE) {
            if (VIEW == 2)
                look_added = LASER_HEADING;
            else if (VIEW != 1)
                look_added = U16(0xB904);
        }
    } else
        state = VIEW == 4 ? MANTA : WALRUS;
    if (state != CARRIER_TYPE) {
        state = state == MANTA ? U8(MANTA_STATES - 1 + VIEW_MANTA) : U8(WALRUS_STATES - 1 + VIEW_WALRUS);
        if (state == 1 || state == 4)
            return state;
        if (state && state != 2) {
            NOISE_PICTURE = 0xF8;
            for (state = 96; state; --state)
                rnd();
            return CAMERA_LOST;
        }
    }
    if (state && !SUB_PAGE && !(THING_AT(LIVE)->side & AUTOPILOT))
        CONTROL_HIDES = 1;
    VIEW_READY = 1;
    return CAMERA_VIEW;
}

void camera_back(void)
{
    thing_t *live = THING_AT(LIVE);

    if (!VEHICLE_LIVE || EYE_WRITTEN)
        return;
    EYE_WRITTEN = 1;
    live->heading = EYE_THING->heading - look_added;
    live->pitch = VIEW_PITCH;
    live->turn = VIEW_TURN;
}
