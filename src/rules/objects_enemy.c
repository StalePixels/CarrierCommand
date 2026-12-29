/* How the enemy carrier sails and fires, and what the islands send: fighters and turrets. */
#define OBJECTS_SECOND
#include "rules/objects_in.h"

#define TEXT_STOCKPILE_LOST 0xE351
#define WARN_ATTACK 0xBB25
#define WARN_HOME_TAKEN 0xBB2E
#define WARN_TAKEN 0xBB2B
#define NAME_TAKEN 0xAE6A

static void take_target(thing_t *t, uint16_t at)
{
    TARGET_AT(t) = at;
    t->target_type = THING_AT(at)->type;
}

/* The place of the island that the enemy goes to, as a point at ENEMY_GOAL_POINT. */
static void goal_place(void)
{
    const island_t *island = ISLAND(ENEMY_GOAL);
    point_t *goal = POINT_AT(ENEMY_GOAL_POINT);

    place_put(&goal->x, island_place(island->x));
    place_put(&goal->y, island_place(island->y));
}

/* Its turn is a timer, so it sails without it. */
static void sail(thing_t *t)
{
    static int8_t timer;

    timer = t->turn;
    t->turn = 0;
    step(t);
    if (TIME_LAPSE)
        step(t);
    t->turn = timer;
}

/* 1: the timer of two bytes is at its end. */
static uint8_t time_over(thing_t *t)
{
    if (--t->turn)
        return 0;
    return !--t->timer;
}

/* It sails round the island by its sides, until it is on the side of its goal. */
static void leave_island(thing_t *t)
{
    static uint8_t side, course;
    static int8_t error;
    const island_t *here = ISLAND(ENEMY_ISLAND), *goal = ISLAND(ENEMY_GOAL);

    side = (uint8_t)(bearing_to_point(t, POINT_AT(ENEMY_FROM_XY - 1)) + 160) >> 6;
    course = angle_of((int16_t)((uint16_t)(uint8_t)(goal->x - here->x) << 8),
                      (int16_t)((uint16_t)(uint8_t)(goal->y - here->y) << 8)) + 32;
    switch (((course >> 6) - side) & 3) {
    case 0:
        if (ENEMY_GOAL == ENEMY_ISLAND) {
            t->state = 3;
            t->group &= ~0x40;
            t->timer = 255;
            return;
        }
        goal_place();
        course = bearing_to_point(t, POINT_AT(ENEMY_GOAL_POINT));
        error = (int8_t)(course - HEAD(t));
        if (size8(error) < 20) {
            WANTED(t) = 85;
            t->group &= ~0x20;
            t->timer = 0;
            if (size8(error) < 3) {
                t->state = 3;
                HEAD(t) = course;
                break;
            }
        }
        HEAD(t) += 2 * sign(error);
        break;
    case 2:
        error = (int8_t)(((uint8_t)(side + 1) << 6) - HEAD(t));
        if (size8(error) >= 65)
            error = (int8_t)(error + 128);
        if (size8(error) < 7)
            WANTED(t) = 30;
        HEAD(t) += 2 * sign(error);
        break;
    default:
        ENEMY_DECK_SHUT = 1;
        if (((course >> 6) - side) & 2)
            side -= 2;
        course = (uint8_t)(side + 1) << 6;
        error = (int8_t)(course - HEAD(t));
        if (size8(error) < 5) {
            WANTED(t) = 50;
            if (size8(error) < 3) {
                HEAD(t) = course;
                break;
            }
        }
        HEAD(t) += 2 * sign(error);
    }
    gain_speed(t);
    sail(t);
}

/* `limit` is in units of 256. */
static uint8_t near_goal(const thing_t *t, uint8_t limit)
{
    const point_t *goal = POINT_AT(ENEMY_GOAL_POINT);
    static int16_t d;

    d = t->x.high - goal->x.high;
    if ((uint16_t)(d < 0 ? -d : d) >= limit)
        return 0;
    d = t->y.high - goal->y.high;
    return (uint16_t)(d < 0 ? -d : d) < limit;
}

static void sail_to_goal(thing_t *t)
{
    ENEMY_DECK_SHUT = 1;
    if (t->timer != 255)
        ++t->timer;
    if (near_goal(t, 64)) {
        WANTED(t) = 50;
        if (near_goal(t, 36)) {
            WANTED(t) = 0;
            ENEMY_DECK_SHUT = 0;
            if (!t->speed)
                t->state = 4;
        } else {
            goal_place();
            HEAD(t) += sign((int8_t)(bearing_to_point(t, POINT_AT(ENEMY_GOAL_POINT)) - HEAD(t)));
        }
    }
    gain_speed(t);
    if (TIME_LAPSE && t->timer != 255)
        ++t->timer;
    sail(t);
}

/* A neutral island gets a base. */
static void build_base(island_t *island)
{
    static uint8_t resources, kind;
    uint8_t *works;

    resources = ENEMY_COUNT(2);
    if ((uint8_t)(resources << 1) != ENEMY_COUNT(3))
        kind = (uint8_t)(resources << 1) < ENEMY_COUNT(3) ? 2 : 3;
    else if ((uint8_t)(resources << 1) >> 2 < ENEMY_COUNT(1))
        kind = 1;
    else
        kind = rnd() & 0x80 ? 3 : 2;
    ++ENEMY_COUNT(kind);
    island->flags = (island->flags & 0x18) | kind << 5 | ISLAND_BASE | ISLAND_ENEMY;
    island->part[0] = (island->part[0] & HAS_RUNWAY) | 0x50;
    island->part[1] = LEVEL_BROKEN;
    island->part[2] = LEVEL_BROKEN;
    works = AT(WORKS_AT + (uint8_t)(ENEMY_ISLAND << 2));
    if (NEAR_ISLAND == ENEMY_ISLAND) {
        BUILDING_2->flags = ALIVE;
        COMMAND_CENTRE->flags = ALIVE;
        BUILDING_2->type = kind + 3;
        /* a fault: near the player, the works of island `kind` start in place of its own */
        works = AT(WORKS_AT + (uint8_t)(kind << 2));
    }
    works[0] &= 0x7F;
    works[1] = 40;
    works[2] &= 0x7F;
    works[3] = 0;
}

static void take_island(thing_t *t)
{
    static uint8_t number;
    island_t *island;

    if (!time_over(t))
        return;
    t->state = 0;
    t->timer = 1;
    number = ENEMY_ISLAND;
    if (!number)
        warning(WARN_HOME_TAKEN);
    else
        warning_island(number, WARN_TAKEN, NAME_TAKEN);
    if (number && STOCKPILE_ISLAND == number) {
        STOCKPILE_ISLAND = 0;
        U8(0xBB3B) = 0;                 /* the low byte of STOCKPILE_AT: island 0 */
        message(TEXT_STOCKPILE_LOST);
    }
    island = ISLAND(number);
    if (island->flags & ISLAND_PLAYER) {
        if (rnd() < 80)
            ++ENEMY_VISITS;
        if (number == 0 || number == 31 || rnd() < 200) {
            island->flags = (island->flags & 0xF8) | ISLAND_ENEMY;
            island->part[0] |= 0x10;
            number = ISLAND_TYPE(island);
            if (number)
                ++ENEMY_COUNT(number);
            return;
        }
        for (number = 0; number != 3; ++number)
            island->part[number] = (island->part[number] & 0x7F) | LEVEL_BROKEN;
    }
    build_base(island);
}

/* --- its weapons ------------------------------------------------------- */

/* What the missile goes for, or 0. Each number of the original's row of random numbers is used once. */
static uint16_t missile_target(thing_t *t)
{
    static uint8_t r;
    const thing_t *target;

    if (VEHICLE_LIVE && near_thing(t, THING_AT(LIVE), 3500) && rnd() >= 170)
        return LIVE;
    r = rnd();
    if (t->group & 8) {
        if (r < 25)
            return CARRIER_AT;
    } else if (t->group & 4) {
        if ((uint8_t)(r >> 2 | r << 6) < 5)
            return CARRIER_AT;
    }
    r = rnd();
    if (r >= 8)
        return 0;
    if (!(r & 1) && !VEHICLE_LIVE && near_thing(t, THING_AT(LIVE), 5000))
        return LIVE;
    if (rnd() >= 8)
        return 0;
    target = random_target(t, 20);
    return target ? ADDRESS(target) : 0;
}

static uint8_t fire_missile(thing_t *t)
{
    thing_t *shot;
    static uint16_t target;
    static int8_t sine, cosine;

    if (!ENEMY_MISSILES)
        return 0;
    target = missile_target(t);
    if (!target)
        return 0;
    ENEMY_LAUNCH_TIMER = 5;
    shot = missile_from(t);
    shot->group |= 1;
    sines(t->heading, &sine, &cosine);
    place_put(&shot->x, place(&t->x) - (((int16_t)sine << 1) - (sine >> 2)));
    place_put(&shot->y, place(&t->y) - (((int16_t)cosine << 1) - (cosine >> 2)));
    take_target(shot, target);
    HEIGHT_LOW(shot) = 200;
    HEAD(shot) = bearing_to(t, THING_AT(target));
    --ENEMY_MISSILES;
    return 1;
}

static void copy_record(thing_t *to, const thing_t *from, uint8_t bytes)
{
    const uint8_t *p = (const uint8_t *)from;
    uint8_t *q = (uint8_t *)to;

    for (; bytes; --bytes)
        *q++ = *p++;
}

static void launch_manta(thing_t *t)
{
    thing_t *manta;

    if (!ENEMY_MANTAS || ENEMY_MANTAS_OUT >= 3)
        return;
    manta = thing_free();
    copy_record(manta, t, 24);
    thing_setup(manta, ENEMY_MANTA, 0, 0, t);
    take_target(manta, CARRIER_AT);
    ++ENEMY_MANTAS_OUT;
    ENEMY_LAUNCH_TIMER = 15;
    --ENEMY_MANTAS;
    other = manta;
}

void enemy_carrier(thing_t *t)
{
    /* The timer never counts, so nothing is ever made: a fault of the original. */
    if (ENEMY_MAKE_TIMER == 1)
        enemy_products(t);
    if (!--ENEMY_REPAIR) {
        ENEMY_REPAIR = 10;
        if (t->health != 255)
            ++t->health;
    }
    switch (t->state) {
    case 0:
        if (t->group & 0x10 || time_over(t))
            t->state = 1;
        break;
    case 1:
        enemy_chooses(t);
        break;
    case 2:
        leave_island(t);
        break;
    case 3:
        sail_to_goal(t);
        break;
    case 4:
        enemy_arrives(t);
        break;
    case 5:
        take_island(t);
        break;
    case 6:
        enemy_flees(t);
        other = THING(0);
        sail(t);
        break;
    }
    if (!(t->group & 2))
        return;
    if ((int8_t)(ENEMY_LAUNCH_TIMER - 1) >= 0) {
        --ENEMY_LAUNCH_TIMER;
        return;
    }
    if (!fire_missile(t))
        launch_manta(t);
}

static uint8_t near_target(const thing_t *t, uint16_t limit)
{
    return near_thing(t, TARGET(t), limit);
}

static void half_bank(thing_t *t, uint8_t error)
{
    static int8_t wanted;

    wanted = -error;
    wanted >>= 1;
    wanted -= t->turn;
    t->turn += sign(wanted);
}

/* 8 units a step. 1: it is there. */
static uint8_t head_to(thing_t *t, uint8_t angle)
{
    static int8_t error;

    error = (int8_t)(angle - HEAD(t));
    if (size8(error) < 8) {
        HEAD(t) = angle;
        return 1;
    }
    HEAD(t) += 8 * sign(error);
    return 0;
}

/* --- fighters ---------------------------------------------------------- */

void defence_building(void)
{
    static uint8_t flags, in_range;
    thing_t *new;

    if (!BUILDING_2->speed)             /* the fighters on the ground */
        return;
    flags = ISLAND(NEAR_ISLAND)->flags;
    if (!(ISLAND(NEAR_ISLAND)->part[1] & LEVEL_FULL))
        return;
    if (flags & ISLAND_PLAYER)
        in_range = near_thing(BUILDING_2, ENEMY_CARRIER, 20000);
    else if (flags & ISLAND_ENEMY)
        in_range = near_carrier(BUILDING_2, 20000);
    else
        return;
    if (!in_range) {
        FIGHTER_WAIT = 20;
        return;
    }
    if (--FIGHTER_WAIT)
        return;
    FIGHTER_WAIT = 50;
    if (FIGHTERS >= 3)
        return;
    ++FIGHTERS;
    --BUILDING_2->speed;
    new = thing_free();
    copy_record(new, BUILDING_2, 13);
    thing_setup(new, FIGHTER, flags, NEAR_ISLAND, BUILDING_2);
    new->height = 180;
    new->pitch = -64;
    new->turn = -128;
    other = new;
}

/* What the enemy's fighters and turrets go for: with two of a kind it is always the second. */
static uint16_t players_target(void)
{
    static uint8_t found;

    found = find_two(MANTA);
    if (found && rnd() >= 80)
        return two_found[found - 1];
    found = find_two(WALRUS);
    if (found && rnd() < 128)
        return two_found[found - 1];
    return CARRIER_AT;
}

/* It banks by half of its error, but keeps its bank when there is none. */
static void bank_to(thing_t *t, uint8_t angle)
{
    angle -= HEAD(t);
    if (angle)
        half_bank(t, angle);
}

static void approach(thing_t *t)
{
    thing_t *target;
    static uint16_t height;
    static int8_t pitch;

    if (target_lost(t)) {
        t->state = 5;
        step(t);
        return;
    }
    target = TARGET(t);
    bank_to(t, bearing_to(t, target));
    height = target->height + 1000;
    /* no sign: a target below the sea counts one unit less */
    pitch = t->pitch;
    if (height < (uint16_t)t->height || (height < 1000 && height == (uint16_t)t->height))
        pitch += 4;
    else
        pitch -= 4;
    if (size8(pitch) < 40)
        t->pitch = pitch;
    if (near_thing(t, target, 3000))
        t->state = 3;
    if ((uint8_t)t->speed < 100)
        t->speed += 3;
    step(t);
}

static void choose(thing_t *t)
{
    t->state = 2;
    take_target(t, t->side & 1 ? players_target() : ADDRESS(ENEMY_CARRIER));
    approach(t);
}

static void attack(thing_t *t)
{
    static uint8_t error, before;
    static int8_t aim;
    thing_t *shot;

    error = bearing_to(t, TARGET(t)) - HEAD(t);
    before = t->turn;
    half_bank(t, error);
    aim = (int8_t)(aim_pitch(t, TARGET(t), CARRY_OF((uint8_t)(t->turn - before), before)) - t->pitch);
    t->pitch += 4 * sign(aim);
    if (size8(aim) < 5 && size8((int8_t)error) < 5 && rnd() < 50) {
        shot = missile_from(t);
        TARGET_AT(shot) = TARGET_AT(t);     /* not its type, so it flies straight on: a fault */
        if (t->target_type == CARRIER_TYPE)
            warning(WARN_ATTACK);
        t->state = 4;
        t->side -= 2;
        if (!(t->side & 6))
            t->state = 6;
    } else if (near_target(t, 1200))
        t->state = 4;
    if ((uint8_t)t->speed >= 50)
        t->speed -= 5;
    step(t);
}

/* Half a loop: on its back, then it rolls, and both are 0. */
static void half_loop(thing_t *t)
{
    static int8_t roll;

    roll = (int8_t)(128 - t->turn);
    if (t->pitch == -128) {
        if (!roll) {
            t->pitch = 0;
            t->turn = 0;
            t->state = 5;
            t->timer = 5;
            step(t);
            return;
        }
        if (size8(roll) >= 120) {
            t->turn = -128;
            step(t);
            return;
        }
    } else if (size8(t->pitch) >= 123)
        t->pitch = -128;
    else
        t->pitch -= 5;
    if (size8(roll) < 8)
        t->turn = 0;
    else
        t->turn += 8 * sign(roll);
    step(t);
}

static void fly_away(thing_t *t)
{
    if (!near_target(t, 5000)) {
        choose(t);
        return;
    }
    if (!--t->timer) {
        t->timer = 5;
        bank_to(t, bearing_to(t, TARGET(t)) + 128);
        if ((uint8_t)t->speed < 120)
            t->speed += 5;
    }
    step(t);
}

/* Its base is there. If not, it is lost from the next step on. */
static void base_there(thing_t *t)
{
    if ((t->side >> 3) == NEAR_ISLAND && ISLAND(NEAR_ISLAND)->part[1] & LEVEL_FULL && !(t->flags & GONE))
        return;
    t->state = 9;
    t->b22 = 0;
    WANTED(t) = 100;
}

static void lands(thing_t *t)
{
    static uint8_t before;
    static int8_t by;

    base_there(t);
    if ((uint16_t)t->height < 200 && near_thing(t, BUILDING_2, 35)) {
        --FIGHTERS;
        ++BUILDING_2->speed;
        t->flags &= ~ALIVE;
        return;
    }
    /* A fault: it means its own turn, and clears that of the thing before it. After a mountain that is a byte of
     * the next island's record: the level of its building. */
    other->turn = 0;
    before = HEAD(t);
    by = 2 * sign((int8_t)(bearing_to(t, BUILDING_2) - before));
    HEAD(t) = before + by;
    other = BUILDING_2;
    t->pitch += 4 * sign((int8_t)(aim_pitch(t, BUILDING_2, CARRY_OF((uint8_t)by, before)) - t->pitch));
    step(t);
}

static void lines_up(thing_t *t)
{
    base_there(t);
    if (size8(t->turn) < 4)
        t->turn = 0;
    else
        t->turn -= 4 * sign(t->turn);
    HEAD(t) += sign((int8_t)(bearing_to(t, BUILDING_2) - HEAD(t)));
    if ((uint8_t)t->speed >= 35) {
        t->speed -= 5;
        step(t);
        return;
    }
    t->speed = 30;
    if (!near_thing(t, BUILDING_2, 300)) {
        step(t);
        return;
    }
    t->state = 8;
    lands(t);
}

static void goes_home(thing_t *t)
{
    static int8_t way;

    base_there(t);
    way = (uint16_t)t->height < 400 ? -1 : 1;
    if ((way < 0) != (t->pitch < 0))
        t->pitch += 2 * way;
    bank_to(t, bearing_to(t, BUILDING_2));
    if (!near_thing(t, BUILDING_2, 1000)) {
        step(t);
        return;
    }
    t->state = 7;
    lines_up(t);
}

static void wanders(thing_t *t)
{
    static uint8_t before, carry, wanted;

    before = t->turn;
    /* WORKAROUND(z88dk or-byte-tests-stale-hl): plain, b22 is used in place of `wanted`. After its test against a
     * static, HL is at the static, and b22 is read and written there. */
    wanted = t->b22;
    if (wanted == before) {
        wanted = (uint8_t)((int8_t)rnd() >> 3);
        t->b22 = wanted;
    }
    t->turn += sign((int8_t)(wanted - before));
    carry = CARRY_OF((uint8_t)(t->turn - before), before);
    t->pitch += (uint16_t)t->height < 600 + carry ? -2 : 2;
    gain_speed(t);
    step(t);
}

void fighter(thing_t *t)
{
    if (!t->fuel || (!--t->fuel_timer && (t->fuel_timer = 5, !--t->fuel))) {
        t->turn += 4 * sign((int8_t)-t->turn);
        t->pitch += 2 * sign((int8_t)(64 - t->pitch));
        step_free(t);
        step_straight(t);
        if (t->height < 0)
            destroy(t);
        return;
    }
    if (t->state >= 3 && t->state <= 5 && target_lost(t)) {
        t->state = 5;
        step(t);
        return;
    }
    switch (t->state) {
    case 0:
        t->timer = 8;
        t->state = 1;
        /* fall through */
    case 1:
        t->turn += 16;
        t->pitch += 8;
        t->speed += 8;
        if (--t->timer)
            step_straight(t);
        else
            choose(t);
        break;
    case 2:
        approach(t);
        break;
    case 3:
        attack(t);
        break;
    case 4:
        half_loop(t);
        break;
    case 5:
        fly_away(t);
        break;
    case 6:
        goes_home(t);
        break;
    case 7:
        lines_up(t);
        break;
    case 8:
        lands(t);
        break;
    case 9:
        wanders(t);
        break;
    }
}

/* --- turrets ----------------------------------------------------------- */

#define FULL_LOAD 0x1C                  /* missiles, bits 2 to 4 of `side` */

static uint8_t rest_heading(const thing_t *t)
{
    return (uint8_t)(t->side << 6) + 32;
}

static void turret_rests(thing_t *t)
{
    if (head_to(t, rest_heading(t))) {
        --t->state;
        t->timer = 10;
    }
}

static void turret_follows(thing_t *t)
{
    static uint8_t angle;

    if (target_lost(t) || !--t->timer)
        goto stops;
    angle = bearing_to(t, TARGET(t));
    if (size8((int8_t)(rest_heading(t) - angle)) >= 95)
        goto stops;
    if (!head_to(t, angle) || t->timer >= 5)
        return;
    t->side -= 4;
    if (t->target_type == CARRIER_TYPE)
        warning(WARN_ATTACK);
    t->state = 0;
    t->timer = 10;
    other = missile_from(t);
    return;
stops:
    t->state = 0;
    t->timer = 10;
}

void turret(thing_t *t)
{
    static uint8_t flags;
    static uint16_t target;

    if (!(NEAR_LEVEL(0) & LEVEL_FULL)) {
        if (rnd() < 5)
            destroy(t);
        return;
    }
    if (t->state == 2) {
        turret_follows(t);
        return;
    }
    if (!t->state) {
        if (--t->timer)
            return;
        t->timer = 10;
        if (!--t->fuel) {
            t->fuel = 10;
            if ((t->side & FULL_LOAD) != FULL_LOAD)
                t->side += 4;
        }
        t->state = 1;
    }
    if (!(t->side & FULL_LOAD)) {
        turret_rests(t);
        return;
    }
    flags = U8(NEAR_ISLAND_AT + 2) & 7;
    if (flags == ISLAND_NEUTRAL)
        return;
    target = flags & ISLAND_PLAYER ? ADDRESS(ENEMY_CARRIER) : players_target();
    if (!near_thing(t, THING_AT(target), 10000)) {
        turret_rests(t);
        return;
    }
    t->state = 2;
    t->timer = 50;
    take_target(t, target);
    turret_follows(t);
}
