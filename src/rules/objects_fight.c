/* Collisions, damage, and how things end. */
#include "rules/objects_in.h"

#define TOP 21                          /* types */

uint8_t mark;

static uint16_t own_x, own_y, own_height;       /* of the thing that moved, before a bounce */
static uint8_t stop;                    /* no more tests for this thing */

/* The message texts, by their address in the original. */
#define TEXT_FATAL_DAMAGE 0xE1D1
#define TEXT_BASE_LOST 0xE1E1
#define TEXT_COLLISION 0xB066
#define TEXT_ALL_WON 0xE127
#define WARN_FREE 0xBB2C
#define NAME_FREE 0xAE6C
#define WARN_FRIENDLY 0xBB2F
#define NAME_FRIENDLY 0xAEA0

uint8_t damage_of(const thing_t *t)
{
    static uint8_t type;

    type = t->type;
    mark = 0;
    if (type < DEBRIS) {
        mark = 1;
        return type;
    }
    if (t->flags & FLIES) {
        if (type == LASER)
            return t->state;
        if (type == MISSILE)
            return 35;
        return (size8(t->speed) >> 1) + 20;
    }
    switch (type) {
    case WALRUS:
        return size8(t->speed) + 10;
    case TURRET:
        return 10;
    case MISSILE:
    case BOMB:
        return 250;
    case VIRUS:
        mark = 1;
        return 18;
    case POD:
    case FIGHTER:
        return 20;
    }
    mark = 1;
    return 9;
}

/* The island is damaged: its network stops and its turrets are no longer built again. */
void alarm_island(void)
{
    U8(WORKS_AT + (uint8_t)(NEAR_ISLAND << 2)) &= 0x7F;
    NEAR_LEVEL(2) &= ~COMPLETE;
}

#define PIECES 0xFBED                   /* bank 6: how many pieces a wreck of each type has */

static void explode(thing_t *t)
{
    static uint8_t left, r, turned;

    if (t->type >= TOP)
        return;
    left = table8(PAGE_ORIG_6, PIECES + t->type);
    if (!left)
        return;
    SOUND_HIT = 32;
    if (t->type != LASER && t->type != MISSILE)
        SOUND_EXPLOSION = 128;
    do {
        thing_t *piece = thing_free();
        const uint8_t *from = (const uint8_t *)t;
        uint8_t *to = (uint8_t *)piece;
        static uint8_t n;

        for (n = 24; n; --n)
            *to++ = *from++;
        thing_setup(piece, DEBRIS, 0, 0, t);
        r = (rnd() & 63) + 40;
        if ((uint16_t)piece->height > 100)
            r -= 50;
        piece->b22 = r;
        r = rnd();
        turned = (uint8_t)(r << 3) | r >> 5;
        piece->speed = (int8_t)r >> 2 & 0xF8;
        piece->b23 = (int8_t)turned >> 2 & 0xF8;
        piece->fuel = (r & 31) - 15;
        piece->side = (turned & 31) - 15;
        other = piece;
    } while (--left);
}

void destroy(thing_t *t)
{
    explode(t);
    thing_gone(t);
}

static void destroy_for_points(thing_t *t)
{
    points_for(t);
    destroy(t);
}

/* The island has no owner any more. */
static void centre_falls(thing_t *t)
{
    uint8_t *island = AT(NEAR_ISLAND_AT + 2);

    t->flags |= GONE;
    if ((*island & 0xE1) == 0x81)
        message_last(TEXT_BASE_LOST);
    *island = (*island & 0xF8) | ISLAND_NEUTRAL;
    ++island;
    *island = (*island & HAS_RUNWAY) | LEVEL_BROKEN;
}

void wreck(thing_t *t)
{
    SOUND_EXPLOSION = 128;
    points_for(t);
    explode(t);
    if (t->type < CENTRE) {
        t->flags &= ~ALIVE;
        message(TEXT_COLLISION);
        return;
    }
    alarm_island();
    if (t->type == CENTRE)
        centre_falls(t);
    else
        NEAR_LEVEL(1) = 0x50;
}

void all_islands_won(void)
{
    score_add(10000);
    message_last(TEXT_ALL_WON);
}

/* The original's distance: 1: a is nearer to b than `limit`. With `borrow` it takes one more away. */
static uint8_t within(uint16_t a, uint16_t b, uint16_t limit, uint8_t borrow)
{
    static uint16_t d;
    static uint8_t less;

    d = a - b - borrow;
    less = borrow ? a <= b : a < b;
    if ((int16_t)d < 0)
        d = -d;
    return d < limit + less;
}

static uint16_t gap(uint16_t a, uint16_t b)
{
    static uint16_t d;

    d = a - b;
    return (int16_t)d < 0 ? -d : d;
}

/* 1: x and y are both nearer than `limit`. Only the low 16 bits count. */
static uint8_t beside(const thing_t *t, uint16_t limit)
{
    if (gap(own_x, (uint16_t)t->x.high << 8 | t->x.low) >= limit)
        return 0;
    return gap(own_y, (uint16_t)t->y.high << 8 | t->y.low) < limit;
}

/* A Walrus goes back, and is under manual control. */
static void bounce(thing_t *t)
{
    static int8_t speed;

    speed = -t->speed;
    t->speed = speed;
    step(t);
    t->speed = sign(speed) * 8;
    WANTED(t) = 0;
    t->turn = 0;
    t->side &= ~(BUSY | AUTOPILOT);
    if (PAGE == 15 && LIVE == ADDRESS(t)) {
        SOUND_THUD = 30;
        lights_steering(t->side);
    }
}

/* t takes the damage of `by`. 1: it is destroyed. */
static uint8_t suffer(thing_t *t, const thing_t *by)
{
    static uint8_t loss, turn, marked, health;

    loss = damage_of(by);
    marked = mark;
    if (t->type == WALRUS && (by->type == DRONE_1 || by->type == DRONE_2 || by->type == TURRET || by->type == WALRUS))
        bounce(t);
    if (marked) {
        if (loss == 18)
            loss = 20;
        else {
            loss = size8(CARRIER->speed) >> 2;
            turn = size8(CARRIER->turn) >> 2;
            if (loss < turn)
                loss = turn;
            loss += 10;
        }
    }
    health = t->health;
    marked = health < loss;
    health -= loss;
    if (marked)
        destroy_for_points(t);
    t->health = health;
    if (!marked)
        SOUND_HIT = 32;
    return marked;
}

/* A shot does no harm to the vehicle that it comes from in its first steps. */
static uint8_t armed(const thing_t *t, uint8_t against)
{
    static uint8_t age, owner;

    switch (t->type) {
    case LASER:
    case MISSILE:
        age = 4;
        break;
    case BOMB:
    case VIRUS:
        age = 6;
        break;
    case POD:
        age = 7;
        break;
    default:
        return 1;
    }
    owner = t->group & 3;
    if (owner < 2 || against != (owner == 2 ? WALRUS : MANTA))
        return 1;
    return t->timer >= age;
}

static void meet_thing(thing_t *t, thing_t *with)
{
    static uint16_t limit;
    static uint8_t is_drone, state;

    limit = 90;
    is_drone = t->type == DRONE_1 || t->type == DRONE_2;
    if (is_drone && t->health >= 20)
        limit = (uint16_t)t->health << 2;
    if (!beside(with, limit) || !within(own_height, with->height, limit, 1))
        return;
    if (is_drone) {
        if (with->type == MISSILE && with->side & 1) {
            state = t->health < 25;
            t->health -= 25;
            if (state)
                destroy(t);
            destroy(with);
            score_add(20);
            other = with;
            return;
        }
        if (!beside(with, 90) || own_height > 50)
            return;
    }
    if (!armed(t, with->type) || !armed(with, t->type))
        return;
    if (t->type == WALRUS || with->type == WALRUS) {
        state = t->type == WALRUS ? t->state : with->state;
        if ((int8_t)(state - 1) < 0)
            return;
    }
    state = suffer(t, with);
    suffer(with, t);
    other = with;
    if (state) {
        other = t;
        stop = 1;
    }
}

/* What hits a building of a base. `loss` and `marked` are the damage of t. */
static void hit_building(thing_t *t, thing_t *building, uint8_t loss, uint8_t marked)
{
    uint8_t *level = AT(NEAR_ISLAND_AT + 3), *works;
    static uint8_t built, kind, island;

    if (building->type != CENTRE)
        ++level;
    island = NEAR_ISLAND;
    if (!(*level & LEVEL_FULL)) {
        built = *level & 15;
        alarm_island();
        if (marked)
            loss = 20;
        loss = (loss >> 4) + 1;
        if (built > loss) {
            *level -= loss;
            score_add_island(50);
            return;
        }
        *level = (*level & 0x70) | LEVEL_BROKEN;
        score_add_island(100);
        if (building->type != CENTRE)
            return;
        warning_island(island, WARN_FREE, NAME_FREE);
        score_add_island(900);
        centre_falls(building);
        return;
    }
    if (marked) {
        if (building->type == CENTRE && size8((int8_t)(HEAD(t) - 0xC0)) < 8 &&
            within((uint16_t)t->y.high << 8 | t->y.low, (uint16_t)building->y.high << 8 | building->y.low, 80, 1) &&
            U8(NEAR_ISLAND_AT + 2) & ISLAND_ENEMY) {
            /* the virus: the island changes sides with all that stands on it */
            warning_island(island, WARN_FRIENDLY, NAME_FRIENDLY);
            score_add(750);
            level = AT(NEAR_ISLAND_AT + 2);
            *level = (*level & 0x78) | 0x81;
            kind = *level >> 5 & 3;
            level[1] |= 0x10;
            if (kind != 1) {
                works = AT(WORKS_AT + (uint8_t)(island << 2));
                works[0] = 0x81;
                works[2] &= 0x7F;
                if (kind != 3)
                    works[2] |= 0x80;
            }
            if (friendly_islands() == 32)
                all_islands_won();
            return;
        }
        loss = 20;
    }
    if (building->health >= loss) {
        building->health -= loss;
        score_add_island(10);
        return;
    }
    alarm_island();
    if (building->type == CENTRE)
        warning_island(island, WARN_FREE, NAME_FREE);
    wreck(building);
}

/* t is destroyed by what it hit, but a Walrus can bounce. */
static void crash(thing_t *t, thing_t *into)
{
    static uint8_t loss, marked, own, most;

    loss = damage_of(t);
    marked = mark;
    other = into;
    stop = 1;
    if (t->type == WALRUS) {
        own = loss;
        if (into->type == CARRIER_TYPE &&
            (size8((int8_t)(HEAD(t) - HEAD(into))) >= 40 || size8(t->speed - into->speed) >= 18)) {
            most = (size8(into->speed) >> 1) + 20;
            if (own < most)
                own = most;
            most = (size8(into->turn) >> 1) + 15;
            if (own < most)
                own = most;
        }
        bounce(t);
        most = t->health < own;
        t->health -= own;
        if (most)
            destroy(t);
        else
            stop = 0;
    } else
        destroy(t);
    other = into;
    if (into->type >= CENTRE)
        hit_building(t, into, loss, marked);
}

static void hit_enemy_carrier(thing_t *t, thing_t *enemy)
{
    static uint8_t loss, marked, lives;

    if (t->type == ENEMY_MANTA && (t->state == 0 || t->state == 5))
        return;
    loss = damage_of(t);
    marked = mark;
    lives = 0;
    if (t->type == WALRUS) {
        bounce(t);
        lives = t->health >= 10;
        t->health -= 10;
    }
    if (!lives)
        destroy(t);
    other = enemy;
    if (marked)
        loss = loss == 18 ? 30 : t->health >> 3;
    loss = (loss >> 1) + 1;
    lives = enemy->health >= loss;
    enemy->health -= loss;
    if (lives)
        score_add(25);
    else
        wreck(enemy);
}

static uint8_t steps_of_16(uint16_t a, uint16_t b)
{
    return (uint8_t)((int16_t)(a - b) >> 4);
}

/* A thing that does not count for the carrier: it starts, or it is aboard. */
static uint8_t aboard(const thing_t *t)
{
    static uint8_t age, state;
    static uint16_t states, things;

    age = 4;
    switch (t->type) {
    case MISSILE:                       /* only from its own side */
        if ((t->side ^ other->side) & 1)
            return 0;
        return t->timer < age;
    case ENEMY_MANTA:
        if (t->state == 5)
            return 1;
        if (t->state)
            return 0;
        age = 20;
        return t->timer < age;
    case LASER:
        return t->timer < age;
    case MANTA:
        states = MANTA_STATES - 1;
        things = MANTA_THINGS - 2;
        break;
    case WALRUS:
        states = WALRUS_STATES - 1;
        things = WALRUS_THINGS - 2;
        break;
    default:
        return 0;
    }
    if (U8(states + NUMBER(t)))
        return 0;
    state = THING_AT(U16(things + 2 * NUMBER(t)))->state;
    if (state == 3)
        return 0;
    return state != 4 || t->type != WALRUS || t->side & HOLDS;
}

#define PARTS 0xBB00                    /* the eight parts of the carrier, in percent */

static void meet_carrier(thing_t *t, thing_t *ship)
{
    static int8_t sine, cosine, along, across;
    static uint8_t loss, forward, side, *part;

    other = ship;
    if (aboard(t))
        return;
    if (!beside(ship, 950) || own_height > 221)
        return;
    sines_byte(-HEAD(ship), &sine, &cosine);
    along = steps_of_16((uint16_t)t->y.high << 8 | t->y.low, (uint16_t)ship->y.high << 8 | ship->y.low);
    across = steps_of_16((uint16_t)t->x.high << 8 | t->x.low, (uint16_t)ship->x.high << 8 | ship->x.low);
    side = size8((int8_t)(product(cosine, across) + product(sine, along)));
    along = (int8_t)(product(cosine, along) - product(sine, across));
    forward = size8(along);
    if (own_height <= 126) {            /* the hull */
        if (side >= 22 || forward >= 57)
            return;
        if (ship->side & 1) {
            hit_enemy_carrier(t, ship);
            return;
        }
        if (forward < 10)
            part = AT(PARTS + 5);
        else
            part = along < 0 && forward >= 40 ? AT(PARTS + 6) : AT(PARTS);
    } else {                            /* the tower */
        if (side >= 14 || size8((int8_t)(along + 25)) >= 16)
            return;
        if (ship->side & 1) {
            hit_enemy_carrier(t, ship);
            return;
        }
        loss = rnd();
        part = loss < 50 ? AT(PARTS + 7) : AT(PARTS + 1) + (loss & 3);
    }
    loss = damage_of(t) >> 1;
    if (mark)
        loss = loss == 9 ? 8 : 2;
    *part = *part < loss ? 0 : *part - loss;
    /* the turret counts as the superstructure: a fault of the original */
    if (!CONDITION(0) || !CONDITION(2))
        message_last(TEXT_FATAL_DAMAGE);
    crash(t, ship);
}

/* The places of the hits on a building: half its width, and half its height. */
#define BUILDING_WIDTH 0xF5B7           /* bank 6: words, by kind */
#define BUILDING_HEIGHT 0xF5BF

static void meet_scenery(thing_t *t, thing_t *with)
{
    static uint8_t kind;
    static uint16_t half;

    if (with->type == CARRIER_TYPE) {
        meet_carrier(t, with);
        return;
    }
    if (with->type == VOLCANO) {
        if (own_height > 759)
            return;
        half = (1009 - own_height) >> 1;
        if (beside(with, half + (half >> 1) + 130))
            crash(t, with);
        return;
    }
    if (with->flags & GONE)
        return;
    kind = with->type - CENTRE;
    if (kind > 3 || NEAR_LEVEL(kind ? 1 : 0) & LEVEL_BROKEN)
        return;
    half = word_of(PAGE_ORIG_6, BUILDING_HEIGHT + 2 * kind);
    if (beside(with, word_of(PAGE_ORIG_6, BUILDING_WIDTH + 2 * kind)) && within(own_height, half, half, 0) && t->type != FIGHTER)
        crash(t, with);
}

/* How near the enemy carrier is to the player's, and when it flees. */
static void watch_player(thing_t *t)
{
    if (!(t->side & 1))
        return;
    if (!(t->group & 1)) {
        t->group &= ~0x10;
        if (!near_carrier(t, 30000))
            return;
        t->group |= 0x10;
    }
    range_level(t);
    if (!(t->group & 2))
        return;
    if (t->health >= 50) {
        if (!(t->group & 4))
            return;
        if (t->health >= 130 && (!(t->group & 8) || t->health >= 250))
            return;
    }
    t->state = 6;
}

/* No hit is from 1024 units or more, so the bytes 8 to 15 of a place differ by 4 at most. */
#define FAR 4

/* Tests thing `number` against all before it, the island's record left out. After its first hit on scenery
 * it is not tested again. A thing that a carrier or a drone destroyed goes on to the next test, as in the
 * original. */
void collide(thing_t *t, uint8_t number)
{
    static uint8_t left, at_x, at_y, groups;
    const uint8_t *p;
    thing_t *with;

    if (number < 2)
        return;
    if (t->type < DEBRIS) {
        if (t->type == CARRIER_TYPE)
            watch_player(t);
        return;
    }
    if (t->type == DEBRIS)
        return;
    own_x = (uint16_t)t->x.high << 8 | t->x.low;
    own_y = (uint16_t)t->y.high << 8 | t->y.low;
    own_height = t->height;
    stop = 0;
    at_x = (own_x >> 8) + FAR;
    at_y = (own_y >> 8) + FAR;
    groups = t->group & 0xC0;
    p = (const uint8_t *)CARRIER;
    for (left = number - 1; left; --left, p += sizeof(thing_t)) {
        if (!(p[0] & ALIVE) || (uint8_t)(at_x - p[2]) > 2 * FAR || (uint8_t)(at_y - p[7]) > 2 * FAR)
            continue;
        with = (thing_t *)p;
        if (groups & with->group || with->type == DEBRIS)
            continue;
        if (with->type < DEBRIS)
            meet_scenery(t, with);
        else
            meet_thing(t, with);
        if (stop)
            return;
    }
    other = (thing_t *)p;
}

/* A missile comes down on land: the runway. It has a long strip of `built` parts and a short one. */
static uint8_t on_strip(const thing_t *t, int16_t from_y, uint16_t length)
{
    static int32_t d;
    static uint8_t less;

    d = place(&THING(0)->y) + from_y - place(&t->y);
    less = 0;
    if (d < 0) {
        less = 1;
        d = -d;
    }
    if ((uint16_t)d >= 176 + (uint16_t)less)
        return 0;
    if (!length)
        return 0;
    d = place(&t->x) - place(&THING(0)->x) + 2467;
    return d > 0 && (uint16_t)d < length;
}

#define STRIP 617

void missile_lands(const thing_t *t)
{
    static uint8_t runway, parts, loss;
    uint8_t *health = &THING(0)->health;

    if (!(NEAR_LEVEL(0) & HAS_RUNWAY))
        return;
    runway = NEAR_LEVEL(2);
    if (runway & LEVEL_BROKEN)
        return;
    parts = runway & LEVEL_FULL ? 8 : (runway & 15) >> 1;
    if (!on_strip(t, 2290, STRIP * parts) && !on_strip(t, 1940, STRIP))
        return;
    loss = damage_of(t);
    if (mark)
        loss = 10;
    parts = *health < loss;
    *health -= loss;
    if (!parts)
        return;
    *health = 30;
    alarm_island();
    runway = NEAR_LEVEL(2);
    if (runway & LEVEL_FULL)
        runway &= ~LEVEL_FULL;
    else if (runway & 15)
        --runway;
    else
        runway |= LEVEL_BROKEN;
    NEAR_LEVEL(2) = runway;
}
