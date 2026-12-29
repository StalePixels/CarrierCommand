/* Shots and other things that fall, and how the player fires. */
#include "rules/objects_in.h"

#define TEXT_TOO_HOT 0xE2A2
#define TEXT_LAUNCHER 0xE2AC
#define TEXT_LASER 0xE315
#define TEXT_POD_USELESS 0xE148
#define TEXT_POD_LOST 0xE13A
#define TEXT_FRIENDLY 0xE11C
#define WARN_FRIENDLY 0xBB2F
#define NAME_FRIENDLY 0xAEA0

#define LASER_LIFE 40
#define MISSILE_LIFE 50
#define BOMB_LIFE 50
#define VIRUS_LIFE 70

thing_t *missile_from(thing_t *t)
{
    thing_t *shot = thing_free();
    const uint8_t *from = (const uint8_t *)t;
    uint8_t *to = (uint8_t *)shot;
    static uint8_t n;

    for (n = 24; n; --n)
        *to++ = *from++;
    thing_setup(shot, MISSILE, 0, 0, t);
    step(shot);
    step(shot);
    step(shot);
    other = shot;
    return shot;
}

/* Two moves, with a test for hits after the first. */
static void fly_on(thing_t *t, uint8_t number)
{
    if (!step_free(t)) {
        collide(t, number);
        if (!(t->flags & ALIVE) || !step_free(t))
            return;
    }
    if (over_land(t))
        missile_lands(t);
    destroy(t);
}

void laser(thing_t *t, uint8_t number)
{
    if (++t->timer == LASER_LIFE)
        t->flags &= ~ALIVE;
    else
        fly_on(t, number);
}

void missile(thing_t *t, uint8_t number)
{
    static uint8_t angle, before, carry;
    static int8_t error;

    t->turn -= 20;
    if (++t->timer == MISSILE_LIFE) {
        destroy(t);
        return;
    }
    if (t->b23 && t->b23 != 255) {      /* it has a target */
        if (target_lost(t))
            TARGET_AT(t) = 0;
        else {
            angle = bearing_to(t, TARGET(t));
            before = HEAD(t);
            error = (int8_t)(angle - before);
            carry = 1;
            if (size8(error) >= 3) {
                error = 4 * sign(error);
                carry = CARRY_OF((uint8_t)error, before);
                angle = before + error;
            }
            HEAD(t) = angle;
            t->pitch += sign((int8_t)(aim_pitch(t, TARGET(t), carry) - t->pitch));
        }
    }
    fly_on(t, number);
}

void debris(thing_t *t)
{
    static int16_t height;

    t->pitch += t->fuel;
    t->turn += t->side;
    t->b22 = accelerate_fall((int8_t)t->b22);
    height = t->height + (int8_t)t->b22;
    if (height < 0) {
        t->flags &= ~ALIVE;
        return;
    }
    t->height = height;
    speed_x = t->speed;
    speed_y = (int8_t)t->b23;
    move_level(t);
}

void bomb(thing_t *t)
{
    static int16_t height;
    static uint8_t size;

    if (++t->timer == BOMB_LIFE) {
        destroy(t);
        return;
    }
    velocity(t);
    move_level(t);
    t->state = accelerate_fall((int8_t)t->state);
    height = t->height + (int8_t)t->state;
    if (height < 0) {
        if (!over_land(t)) {
            destroy(t);
            return;
        }
        SOUND_THUD = 30;                /* it bounces */
        height = -height;
        size = -t->state;
        t->state = size - (size >> 2);
    }
    t->height = height;
}

void virus(thing_t *t)
{
    if (++t->timer == VIRUS_LIFE) {
        destroy(t);
        return;
    }
    SOUND_FALLING = 1;
    velocity(t);
    move_level(t);
}

/* The island gets a command centre of the player. */
static void pod_lands(thing_t *t)
{
    static uint8_t kind;
    uint8_t *island = AT(NEAR_ISLAND_AT + 2);

    t->flags &= ~ALIVE;
    if (*island & ISLAND_BASE) {
        message(TEXT_POD_USELESS);
        return;
    }
    if (!over_land(t)) {
        message(TEXT_POD_LOST);
        return;
    }
    kind = (t->side & 3) - 1;
    if (!kind)
        kind = 3;
    *island = (*island & 0x18) | 0x81 | (uint8_t)(kind << 5 | kind >> 3);
    island[1] |= 0x10;
    U8(WORKS_AT + 1 + (uint8_t)(NEAR_ISLAND << 2)) = 40;
    COMMAND_CENTRE->flags &= ~GONE;
    BUILDING_2->flags &= ~GONE;
    BUILDING_2->type = kind + 3;
    warning_island(NEAR_ISLAND, WARN_FRIENDLY, NAME_FRIENDLY);
    if (friendly_islands() == 32)
        all_islands_won();
    else {
        score_add(500);
        message(TEXT_FRIENDLY);
    }
}

void pod(thing_t *t)
{
    static int16_t height;

    ++t->timer;
    step(t);
    t->fuel_timer -= 10;
    height = t->height + (int8_t)t->fuel_timer;
    if (height < 0)
        pod_lands(t);
    else
        t->height = height;
}

/* --- fire -------------------------------------------------------------- */

#define WEAPON(t) ((t)->side >> 2 & 3)          /* 0 none, 1 missiles, 2 laser, 3 bombs and pods */
#define WEAPON_BITS 0x0C
#define NO_POD 255
#define FIRST_POD_LIGHT 4               /* icons 4 to 6 */
#define TURRET_MISSILES 62              /* icon */
#define LOCK_PASSES 12
#define STEERED 255

/* The kind of weapon that a place holds. */
static uint8_t weapon_kind(uint8_t code)
{
    if (!code)
        return 2;
    if (VIEW == 4)
        return code < 2 ? 3 : 1;
    return code < 5 ? 3 : 1;
}

/* The first of the three places with that kind, or 0. */
static uint8_t *find_weapon(uint8_t *places, uint8_t kind)
{
    static uint8_t left;

    for (left = 3; left; --left, ++places)
        if (*places != NO_POD && weapon_kind(*places) == kind)
            return places;
    return 0;
}

static void weapon_off(void)
{
    THING_AT(LIVE)->side &= ~WEAPON_BITS;
    lights_off(FIRST_POD_LIGHT, 3);
}

/* A missile needs two presses. The first marks what is in the sight, the second, soon after and on the same
 * page, gives 1. */
static uint8_t locked(void)
{
    if (MISSILE_STEERED) {
        MISSILE_STEERED = 0;
        if (PAGE == MARKED_PAGE)
            return 1;
    }
    if (sight_found()) {
        MISSILE_STEERED = LOCK_PASSES;
        MARKED_PAGE = PAGE;
    }
    return 0;
}

/* The laser turret of the carrier has a zoom, which makes the same way on the picture a smaller angle. */
static int16_t zoomed(int16_t v)
{
    if (VIEW == 2)
        v >>= MAGNIFICATION;
    return v;
}

static void aim_laser(thing_t *shot)
{
    static uint8_t angle;
    static int8_t up;

    if (sight_found()) {
        thing_t *target = THING_AT(SIGHT_THING);

        angle = bearing_to(target, EYE_THING) + 128;
        HEAD(shot) = angle;
        shot->pitch = -aim_pitch(target, EYE_THING, angle < 128);
        return;
    }
    shot->heading = EYE_THING->heading + zoomed((int16_t)((uint16_t)(uint8_t)(U8(0xB9BB) - 96) << 8) >> 2);
    up = (int8_t)(U8(0xB9BD) - 44) >> 2;
    up = up == -1 ? 0 : up >> 1;
    shot->pitch = zoomed((int16_t)up << 8) >> 8;
}

/* When no record is free, the search for one loses the type of the shot, and the shot becomes what record 21 is,
 * for an unknown vehicle: a fault of the original. The result is that number. */
static uint8_t lost_type(void)
{
    const thing_t *t = THING(5);
    static uint8_t left;

    for (left = 17; left; --left, ++t)
        if (t->type == DEBRIS && t->timer)
            return 0xF0;
    return 0xF5;
}

/* A new shot leaves the live vehicle, from the place of the camera. */
static void launch(uint8_t type)
{
    thing_t *shot = thing_free(), *live = THING_AT(LIVE);
    const uint8_t *from = (const uint8_t *)EYE_THING;
    uint8_t *to = (uint8_t *)shot;
    static uint8_t n, number;
    static int16_t up;

    number = 0;
    if (shot->flags & ALIVE) {
        number = lost_type();
        type = THING(21)->type;
    }
    for (n = 24; n; --n)
        *to++ = *from++;
    thing_setup(shot, type, number, 0xFF, live);
    n = VIEW - 1;
    shot->group |= n ? n : 1;
    if (type == MISSILE) {
        SOUND_MISSILE = 30;
        shot->side &= ~1;
        if (PAGE == 15)
            STEERED_AT = ADDRESS(shot);
        TARGET_AT(shot) = SIGHT_THING;
        shot->target_type = SIGHT_TYPE;
    }
    if (type != VIRUS) {
        if (type == LASER)
            SOUND_LASER = 31;
        up = -30;
        if (VIEW != 4) {
            if (type == LASER)
                aim_laser(shot);
            else
                shot->pitch = 0;
            shot->turn = 0;
            up = type == POD ? 70 : 25;
        }
        if (type == BOMB)
            up = -50;
        shot->height += up;
    }
    n = live->speed;
    if (n < 50)
        return;
    if (n >= 75)
        step(shot);
    step(shot);
}

static void fire_laser(uint8_t power)
{
    LASER_POWER = power;
    if (FLASH)                          /* the shot is used, but there is none: a fault of the original */
        return;
    FLASH = 2;
    launch(LASER);
}

static void fire_turret(thing_t *live)
{
    static uint8_t v;

    if (WEAPON(live) != 1) {
        if (CONDITION(4) < 45) {
            message(TEXT_LAUNCHER);
            return;
        }
        if (!locked())
            return;
        if (!--HAMMERHEADS) {
            live->side &= ~WEAPON_BITS;
            light(TURRET_MISSILES, 0);
        }
        launch(MISSILE);
        return;
    }
    v = LASER_HEAT + 2;
    if (v > 32) {
        v = CONDITION(3) - 3;
        if (!(v & 0x80))
            CONDITION(3) = v;
        message(TEXT_TOO_HOT);
        return;
    }
    LASER_HEAT = v;
    v = CONDITION(3);
    if (v < 27)
        message(TEXT_LASER);
    else
        fire_laser((v >> 4 & 7) + 2);
}

static void fire_missiles(thing_t *live, uint8_t *place, uint8_t *places)
{
    static uint8_t last;

    if (VIEW != 3) {                    /* a place of a Manta holds three */
        if (!locked())
            return;
        last = 0;
        if (live->side & HOLDS) {
            live->side &= ~HOLDS;
            *place = 2;
        } else if (*place == 2)
            last = 1;
        else
            live->side |= HOLDS;
    } else {                            /* the player steers the missile of a Walrus */
        thing_t *old = THING_AT(STEERED_AT);

        if (MISSILE_STEERED == STEERED && old->flags & ALIVE && old->type == MISSILE)
            old->b23 = 0;
        TARGET_HIGH = 255;
        MISSILE_STEERED = STEERED;
        live->turn = 0;
        last = *place == 5;
        if (!last)
            --*place;
    }
    if (last) {
        *place = NO_POD;
        if (find_weapon(places, 1))
            live->side &= ~HOLDS;
        else
            weapon_off();
    }
    launch(MISSILE);
}

void fire(void)
{
    thing_t *live = THING_AT(LIVE);
    uint8_t *places, *place;
    static uint8_t kind, number, code;

    kind = WEAPON(live);
    if (!kind)
        return;
    if (VIEW == 2) {
        fire_turret(live);
        return;
    }
    if (VIEW == 3) {
        number = VIEW_WALRUS;
        places = AT(WALRUS_PLACES);
    } else {
        number = VIEW_MANTA;
        places = AT(MANTA_PLACES);
    }
    places += (uint8_t)((number - 1) << 2);
    place = find_weapon(places, kind);
    if (!place)
        return;
    if (kind == 1)
        fire_missiles(live, place, places);
    else if (kind == 2) {
        if (VIEW == 4)
            fire_laser(4);
        else if (WALRUS_SHOTS(VIEW_WALRUS)) {
            --WALRUS_SHOTS(VIEW_WALRUS);
            fire_laser(9);
        }
    } else {
        code = *place;
        *place = NO_POD;
        weapon_off();
        if (code != 1) {
            POD_KIND = code - 1;
            launch(POD);
        } else
            launch(VIEW == 4 ? BOMB : VIRUS);
    }
}

void fire_pass(void)
{
    if (pointer_shown)
        return;
    if (FIRE_STATE & 1)
        fire();
    FIRE_STATE &= ~1;
}
