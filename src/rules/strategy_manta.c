/* The enemy's Mantas, their targets, and what makes or removes a thing. */
#define STRATEGY_BANK
#include <string.h>
#include "rules/strategy.h"
#include "rules/objects.h"
#include "rules/helpers.h"
#include "panel/panel.h"

#define TARGET_ODDS 0xC615              /* bank 7: 256 / n, from n = 1 on */
#define TEXT_VEHICLE_LOST 0xE32E
#define TARGET(t) (*(uint16_t *)&(t)->b22)
#define FREE_RECORDS 17                 /* records 5 to 21 */
#define HEADING_BYTE(t) (*((uint8_t *)&(t)->heading + 1))

enum { TAKE_OFF, LEVEL_OFF, ATTACK, RETURN, TURN_AWAY, LAND, FALL };

uint8_t find_two(uint8_t type)
{
    static uint8_t left, count;
    thing_t *t = THING(5);

    count = 0;
    for (left = 19; left; --left, ++t)
        if (t->flags & 1 && t->type == type) {
            two_found[count] = ADDRESS(t);
            if (++count == 2)
                break;
        }
    return count;
}

/* Two faults are in the search for targets. The test of the range takes the borrow of each subtraction into
 * the next one, so the edge is one unit off in some cases. And a target to the east or north of the hunter
 * overwrites the type that is looked for with a byte of its distance, so what comes after it in the records
 * is found only by chance. */
static uint8_t borrow, wanted;

static uint8_t within(int16_t a, int16_t b, uint16_t range)
{
    uint8_t less = (uint16_t)a < (uint16_t)b || (borrow && a == b);
    uint16_t size = (uint16_t)a - (uint16_t)b - borrow;

    if (size & 0x8000) {
        size = -size;
        wanted = (uint8_t)(size - 1);
    }
    borrow = size < range || (less && size == range);
    return borrow;
}

#define TARGETS 9                       /* the original has room for these, and odds */
static uint16_t targets[TARGETS];
static uint8_t target_count;

static void list_targets(const thing_t *hunter, uint16_t range, uint8_t type)
{
    static uint8_t left;
    thing_t *t = THING(5);

    wanted = type;
    for (left = FREE_RECORDS; left; --left, ++t) {
        if (!(t->flags & 1) || t->type != wanted)
            continue;
        if (wanted == 20 && t->side & 1)
            continue;                   /* a fighter of the enemy */
        borrow = wanted < 20;
        if (within(hunter->x.high, t->x.high, range) && within(hunter->y.high, t->y.high, range)
            && target_count != TARGETS)
            targets[target_count++] = ADDRESS(t);
    }
}

thing_t *random_target(const thing_t *hunter, uint16_t range)
{
    uint8_t odds, r, n = 0;

    target_count = 0;
    list_targets(hunter, range, 20);
    list_targets(hunter, range, 10);
    list_targets(hunter, range, 12);
    if (!target_count)
        return 0;
    odds = table8(PAGE_ORIG_7, TARGET_ODDS + target_count);
    for (r = rnd() & 0xFE; r >= odds; r -= odds)
        ++n;
    return THING_AT(targets[n]);
}

static void speed_towards(thing_t *t, uint8_t wanted)
{
    t->speed += sign(wanted - (uint8_t)t->speed);
}

static void attack(thing_t *t)
{
    thing_t *target = THING_AT(TARGET(t)), *shot;

    if (target_lost(t)) {
        t->state = TURN_AWAY;
        return;
    }
    steer(t, bearing_to(t, target));
    if (!near_thing(t, target, 3500)) {
        climb(t, 450);
        if (t->height & 0xFF00)
            speed_towards(t, 60);
        return;
    }
    if (rnd() >= 25)
        return;
    shot = missile_from(t);
    TARGET(shot) = TARGET(t);
    shot->target_type = t->target_type;
    if (--t->side & 3)
        return;
    if (t->side & 128)
        t->state = RETURN;
    else {
        t->side = (rnd() & 1) + 0x82;   /* the second load: 2 or 3 */
        t->state = TURN_AWAY;
    }
}

static void go_back(thing_t *t)
{
    uint8_t wanted = 125;

    climb(t, 250);
    steer(t, bearing_to(t, ENEMY_CARRIER));
    if (near_thing(t, ENEMY_CARRIER, 2000)) {
        if (!near_thing(t, ENEMY_CARRIER, 30))
            return;
        t->state = LAND;
        wanted = ENEMY_SEEN + 8;        /* a fault: not the speed of the ship, but a byte of its picture */
    }
    speed_towards(t, wanted);
}

static void turn_from(thing_t *t)
{
    thing_t *target = THING_AT(TARGET(t));

    if (ENEMY_DECK_SHUT) {
        t->state = RETURN;
        return;
    }
    if (!target_lost(t)) {
        steer(t, bearing_to(t, target) + 128);
        if (near_thing(t, target, 7000))
            return;
    }
    target = 0;
    if (rnd() >= 85)
        target = random_target(t, 0xBD20);      /* any distance */
    if (!target)
        target = CARRIER;
    TARGET(t) = ADDRESS(target);
    t->target_type = target->type;
    t->state = ATTACK;
}

/* It goes down on the ship when its heading and its roll are right. */
static void land(thing_t *t)
{
    int8_t turn = sign(HEADING_BYTE(ENEMY_CARRIER) - HEADING_BYTE(t)), roll = sign(-t->turn);
    uint16_t height = t->height;

    ENEMY_LAUNCH_TIMER = 100;
    HEADING_BYTE(t) += turn;
    t->turn += roll;
    if (!turn && !roll)
        height -= 10;
    memcpy(&t->x, &ENEMY_CARRIER->x, 8);        /* x, height, y */
    if (height <= 155) {
        ENEMY_LAUNCH_TIMER = 0;
        thing_gone(t);
    } else
        t->height = height;
}

void enemy_manta(thing_t *t)
{
    uint8_t use;
    int8_t faster;

    if ((int8_t)--t->fuel_timer < 0) {
        t->fuel_timer = 40;
        use = ((uint8_t)t->speed >> 5) + 1;
        if (t->fuel < use) {
            t->fuel = 0;
            t->state = FALL;
        } else {
            t->fuel -= use;
            if (t->fuel < 20)
                t->state = RETURN;
        }
    }
    switch (t->state) {
    case TAKE_OFF:
        faster = t->speed + 5;
        t->speed = faster < 0 ? 126 : faster;
        if (++t->timer >= 12) {
            t->state = LEVEL_OFF;
            t->timer = 4;
        }
        break;
    case LEVEL_OFF:
        --t->pitch;
        if (!--t->timer)
            t->state = ATTACK;
        break;
    case ATTACK:
        attack(t);
        break;
    case RETURN:
        go_back(t);
        break;
    case TURN_AWAY:
        turn_from(t);
        break;
    case LAND:
        land(t);
        return;
    default:
        t->pitch += 6 * sign(64 - (uint8_t)t->pitch);
        faster = t->speed + 1;
        t->speed = faster < 0 ? 127 : faster;
    }
    step(t);
}

/* A lost Walrus or Manta: its bay is empty, its orders are those of a new one, and its warnings go.
 * With all records in use a shot can turn into a vehicle with number 0. Its unit is then 255, and the writes
 * go to other places of the state: a fault. */
static void vehicle_lost(thing_t *t, uint8_t unit)
{
    uint8_t manta = t->type == 10, n;
    uint8_t *warned, *places;

    U8((manta ? MANTA_STATES : WALRUS_STATES) + unit) = 3;
    U8((manta ? MANTA_TANKS : WALRUS_TANKS) + unit) = 0;
    U8((manta ? MANTA_SPEED_ORDERS : WALRUS_SPEED_ORDERS) + unit) = manta ? 100 : 20;
    --VEHICLES_IN_USE;
    places = AT((manta ? MANTA_PLACES : WALRUS_PLACES) + (uint8_t)(unit << 2));
    places[0] = places[1] = places[2] = 0xFF;
    places[3] = 0;
    /* near the limit, destroyed, leak, and for a Walrus out of fuel. It is the flag for flight that decides. */
    manta = t->flags & 8;
    warned = AT(WARNINGS + (manta ? 0 : 9) + unit);
    for (n = 0; n != (manta ? 9 : 12); n += 3)
        warned[n] = 0;
    warned[3] = 120;
    SOUND_ALARM = 64;
    message(TEXT_VEHICLE_LOST);
}

static void carrier_drone_lost(uint8_t unit)
{
    DRONE_STATE(unit + 1) = 0;
    warning(WARNINGS + 25 + unit);
    SOUND_ALARM = 64;
    if (!--DRONES_OUT)
        U8(WARNINGS + 24) = 0;          /* drones not on board */
}

void thing_gone(thing_t *t)
{
    uint8_t unit = (t->side & 3) - 1;

    t->flags &= ~1;
    if (ADDRESS(t) == LIVE) {
        VEHICLE_LIVE = 0;
        VIEW_READY = 0;
        pointer_shown = 1;
    }
    switch (t->type) {
    case 10:
    case 12:
        vehicle_lost(t, unit);
        break;
    case 9:
    case 14:
        carrier_drone_lost(unit);
        break;
    case 11:
        --ENEMY_MANTAS_OUT;
        break;
    case 16:
        if (t->b23 == 0xFF)
            MISSILE_STEERED = 0;
        break;
    case 20:
        --FIGHTERS;
        break;
    }
}

void volcano(thing_t *t)
{
    thing_t *smoke;
    uint8_t r, turned;

    if (!(((island_t *)AT(NEAR_ISLAND_AT))->flags & ISLAND_VOLCANO) || rnd() >= 6)
        return;
    smoke = thing_free();
    memcpy(smoke, t, 12);
    thing_setup(smoke, 8, 0, 0, t);
    smoke->height = 0x0300;
    smoke->b22 = 127;
    r = rnd();
    turned = r << 3 | r >> 5;
    smoke->speed = (int8_t)r >> 2;
    smoke->b23 = (int8_t)turned >> 2;
    smoke->fuel = (r & 31) - 15;
    smoke->side = (turned & 31) - 15;
}

static void turret(int8_t x, int8_t y, uint8_t number)
{
    thing_t *t = thing_free();

    t->x.low = THING(0)->x.low;
    t->x.high = THING(0)->x.high + x;
    t->y.low = THING(0)->y.low;
    t->y.high = THING(0)->y.high + y;
    thing_setup(t, 15, number, 0, THING(0));
}

/* On two opposite corners. Which two depends on the number of the island. */
void turrets_rise(uint8_t island)
{
    if (island & 1) {
        turret(10, -10, 21);
        turret(-10, 10, 23);
    } else {
        turret(10, 10, 20);
        turret(-10, -10, 22);
    }
}

#ifndef HOST
/* The entry for main memory, which can pass one pointer: to the address of the hunter and the range. */
thing_t *random_target_of(uint16_t *of)
{
    return random_target((const thing_t *)of[0], of[1]);
}
#endif
