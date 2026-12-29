/* The player's vehicles and drones: Manta, Walrus, the landing on a runway, the two defence drones. */
#define OBJECTS_SECOND
#include "rules/objects_in.h"

#define TEXT_NEAR_LIMIT 0xE308
#define TEXT_FUEL_LEAK 0xE31E
#define TEXT_EMPTY 0xE332
#define TEXT_ABORTED 0xDE7E
#define TEXT_OUT 0xDE77
#define TEXT_RUNWAY 0xE335

/* A value goes one unit towards 0. Where the original turns the sign first, -128 goes the wrong way. */
static int8_t less(int8_t v)
{
    return v - sign(v);
}

static int8_t less_turned(int8_t v)
{
    return v + sign((int8_t)-v);
}

static uint8_t *status_of(const thing_t *t)
{
    return AT((t->type == WALRUS ? WALRUS_STATES : MANTA_STATES) - 1 + NUMBER(t));
}

static point_t *order_of(const thing_t *t)
{
    return POINT_AT((t->type == WALRUS ? ORDER_WALRUS : ORDER_MANTA) + (uint8_t)(7 * (NUMBER(t) - 1)));
}

static void forward(thing_t *t)
{
    gain_speed(t);
    step(t);
}

/* The radio: noise in its picture beyond `limit`, and it is lost beyond `end`. */
static void radio(thing_t *t, uint16_t limit, uint16_t end)
{
    static uint8_t number;

    if (near_carrier(t, limit))
        return;
    if (!near_carrier(t, end))
        t->state = 6;
    number = NUMBER(t);
    if (t->flags & FLIES) {
        U8(0xB97F) |= 1 << ((number - 1) & 7);
        limit = 0xBB0F;
    } else {
        U8(0xB97E) |= 1 << ((number - 1) & 7);
        limit = 0xBB18;
    }
    if (warning(limit + number))
        message(TEXT_NEAR_LIMIT);
}

/* After a launch the camera of the carrier follows the vehicle. */
static void camera_follows(const thing_t *t)
{
    static uint8_t unit;

    if (!FOLLOW_PASSES || (PAGE != 18 && PAGE != 23))
        return;
    unit = FOLLOWED_UNIT;
    if ((unit & 0x80 ? FLIES : 0) != (t->flags & FLIES) || NUMBER(t) != (unit & 0x7F))
        return;
    if (!--FOLLOW_PASSES) {
        LAUNCH_FOLLOW = 0;
        return;
    }
    LAUNCH_ANGLE = angle_of((int16_t)(((uint16_t)t->x.high << 8 | t->x.low) - U16(0xB724)),
                            (int16_t)(((uint16_t)t->y.high << 8 | t->y.low) - U16(0xB729))) - HEAD(CARRIER);
    LAUNCH_FOLLOW = 1;
}

static void burn_fuel(thing_t *t)
{
    static uint8_t use, wait;
    uint8_t is_walrus = t->type == WALRUS;

    if (is_walrus && !t->speed && t->health >= 30)
        return;
    if ((int8_t)--t->fuel_timer >= 0)
        return;
    wait = 30;
    if (t->health < 30) {
        if (warning((is_walrus ? 0xBB1E : 0xBB15) + NUMBER(t)))
            message(TEXT_FUEL_LEAK);
        wait = 10;
    }
    t->fuel_timer = wait;
    use = (size8(t->speed) >> 3 & 31) + 1;
    if (t->fuel >= use) {
        t->fuel -= use;
        return;
    }
    t->fuel = 0;
    WANTED(t) = 0;
    if (is_walrus) {
        if (warning(0xBB21 + NUMBER(t)))
            message(TEXT_EMPTY);
        t->b22 |= 1;
        if (t->state >= 4)
            return;
        *status_of(t) = 2;
    }
    t->state = 6;
    t->timer = 10;
}

/* The place behind the carrier, `length` units for each unit of sine. */
static void behind(place_t *x, place_t *y, uint16_t heading, uint8_t half_dock)
{
    static int8_t s[2];
    static int16_t by;
    static uint8_t i;
    place_t *p = x;

    sines(-heading, &s[0], &s[1]);
    s[1] = -s[1];
    for (i = 0; i != 2; ++i) {
        by = s[i];
        by = half_dock ? (by << 3) - (by >> 1) : by << 5;
        place_put(p, place(p) + by);
        p = y;
    }
}

/* HOME: a copy of the carrier's place and heading. */
static void copy_carrier(thing_t *to, uint8_t bytes)
{
    const uint8_t *from = (const uint8_t *)&CARRIER->x;
    uint8_t *p = (uint8_t *)&to->x;

    for (; bytes; --bytes)
        *p++ = *from++;
}

#define TO_CARRIER 0
#define TO_DOCK 1
#define TO_ORDER 2

static uint8_t bearing_home(const thing_t *t, uint8_t where)
{
    HOME->flags = CARRIER->flags;
    copy_carrier(HOME, 11);
    if (where)
        behind(&HOME->x, &HOME->y, HOME->heading, where == TO_DOCK);
    other = HOME;
    return bearing_to(t, HOME);
}

static void on_deck(thing_t *t)
{
    copy_carrier(t, 11);
    t->height += 105;
    t->pitch = 0;
    t->turn = 0;
}

static void in_dock(thing_t *t)
{
    static uint16_t heading;

    copy_carrier(t, 11);
    HEIGHT_LOW(t) = 30;
    heading = t->heading;
    HEAD(t) += 128;
    t->pitch = 0;
    t->turn = 0;
    behind(&t->x, &t->y, heading, 1);
    other = t;
}

/* The order "hold". A Manta circles, a Walrus stops. 1: the speed changes too. */
static uint8_t hold(thing_t *t)
{
    static int8_t turn, way;

    t->side &= ~BUSY;
    turn = t->turn;
    if (!(t->flags & FLIES)) {
        WANTED(t) = 0;
        t->turn = less_turned(turn);
        return 1;
    }
    climb(t, MANTA_HEIGHT_ORDER(NUMBER(t)));
    if (size8(turn) != 24) {
        way = sign(size8(turn) < 24 ? turn : (int8_t)-turn);
        t->turn = turn + (way ? way : 1);
    }
    return 0;
}

static void go_by(thing_t *t, uint8_t angle)
{
    steer(t, angle);
    if (t->flags & FLIES)
        climb(t, MANTA_HEIGHT_ORDER(NUMBER(t)));
}

/* The autopilot of a vehicle that is out. 1: the speed changes too. */
static uint8_t follow_order(thing_t *t)
{
    point_t *order = order_of(t);
    static uint8_t flies, speed;

    if (order->order == 1)
        return hold(t);
    if (!order->order) {
        go_by(t, bearing_home(t, TO_ORDER));
        return 1;
    }
    flies = t->flags & FLIES;
    if (!near_point(t, order, flies ? 3000 : 1000))
        speed = flies ? MANTA_SPEED_ORDER(NUMBER(t)) : WALRUS_SPEED_ORDER(NUMBER(t));
    else {
        speed = flies ? 20 : 10;
        if (near_point(t, order, flies ? 100 : 50) && (uint8_t)t->speed <= speed) {
            order->order = 1;
            return hold(t);
        }
    }
    WANTED(t) = speed;
    go_by(t, bearing_to_point(t, order));
    return 1;
}

static uint8_t place_taken(uint16_t states)
{
    return !U8(states) || !U8(states + 1) || !U8(states + 2);
}

static void abort_return(thing_t *t)
{
    t->state = 3;
    t->side &= ~BUSY;
    *status_of(t) = 2;
    WANTED(t) = t->type == WALRUS ? 10 : 20;
    order_of(t)->order = 0;
    message(TEXT_ABORTED);
}

/* At the carrier: 1 when it can go down. */
static void arrive(thing_t *t, uint16_t states)
{
    if (place_taken(states) || !carrier_fit()) {
        abort_return(t);
        return;
    }
    t->state = 5;
    *status_of(t) = 0;
    t->speed = 0;
}

/* --- the runway -------------------------------------------------------- */

/* The low bytes of the original's routines for the phases: it takes one for the level of the runway when the
 * island has none, a fault. */
static const uint8_t phase_mark[11] = { 0xE8, 0x3C, 0x8A, 0xC8, 0xF1, 0x0A, 0x2F, 0x51, 0x73, 0x98, 0xC8 };

/* 1: the island has a runway of full length. If not, `level` is what is left of it. */
static uint8_t level;

static uint8_t runway_whole(void)
{
    if (!(NEAR_LEVEL(0) & HAS_RUNWAY))
        return 0;
    level = NEAR_LEVEL(2);
    return level >> 7;
}

static void runway_start(thing_t *t)
{
    static place_t x, y;

    if (!runway_whole() || (uint8_t)t->speed > 40 || (uint8_t)t->pitch > 4 || size8(t->turn) > 5 ||
        size8((int8_t)(HEAD(t) + 64)) > 4 || t->height < 70 || t->height > 499)
        return;
    landing.x = THING(0)->x;
    place_put(&x, place(&THING(0)->x) + 3300);
    place_put(&y, place(&THING(0)->y) + 2290);
    landing.y = y;
    if (!near_place(t, &x, &y, 250))
        return;
    message(TEXT_RUNWAY);
    t->group = 0x80;
    autopilot_on(t);
    lights_steering(t->side);
}

static void turn_to_landing(thing_t *t)
{
    t->heading += (int16_t)(int8_t)(bearing_to_point(t, &landing) - HEAD(t)) << 5;
}

/* Turns it on the ground. */
static uint8_t turned(thing_t *t, int8_t by)
{
    static uint8_t head;

    head = HEAD(t) + by;
    HEAD(t) = head;
    return head;
}

/* Phases 0 to 2: down to the runway, and along it. */
static void come_down(thing_t *t, uint8_t phase)
{
    static uint8_t left;

    switch (phase) {
    case 0:
        WANTED(t) = 30;
        turn_to_landing(t);
        t->turn = less_turned(t->turn);
        if ((uint16_t)t->height <= 50)
            ++t->group;
        else
            t->pitch += sign((int8_t)((uint8_t)(t->height >> 6) + 2 - t->pitch));
        break;
    case 1:
        turn_to_landing(t);
        t->pitch = less_turned(t->pitch);
        if (!near_point(t, &landing, 60))
            break;
        /* b22: the passes with another speed, to stop at the right place. Bit 7: faster */
        left = (uint8_t)((int8_t)(landing.x.low - t->x.low) >> 1);
        if (left & 0x80)
            left = (uint8_t)-left | 0x80;
        t->b22 = left;
        ++t->group;
        HEAD_LOW(t) = 0;
        t->target_type = 6 * NUMBER(t) + 43;
        break;
    case 2:
        left = t->b22;
        WANTED(t) = 30;
        if (left & 0x7F) {
            --left;
            t->b22 = left;
            WANTED(t) = left & 0x80 ? 32 : 28;
        }
        HEAD(t) += sign((int8_t)(0xC0 - HEAD(t)));
        if (!--t->target_type) {
            ++t->group;
            WANTED(t) = 8;
        }
        break;
    }
}

/* Phases 3 to 6: to its stand. */
static void to_stand(thing_t *t, uint8_t phase)
{
    switch (phase) {
    case 3:
        if (t->speed == 8 && turned(t, -4) == 0x80) {
            ++t->group;
            t->target_type = 35;
        }
        break;
    case 4:
        if (!--t->target_type) {
            WANTED(t) = 0;
            ++t->group;
        }
        break;
    case 5:
        if (!t->speed && !turned(t, -4)) {
            ++t->group;
            t->timer = 90;
        }
        break;
    case 6:                             /* it stands: the lift, and new fuel */
        if (t->timer < 170)
            t->timer += 5;
        if (t->fuel != 255)
            ++t->fuel;
        break;
    }
}

/* Phases 7 to 10: back to the runway, and up. 0: a broken runway destroyed it. */
static uint8_t take_off(thing_t *t, uint8_t phase, uint8_t broken)
{
    static uint8_t left;

    switch (phase) {
    case 7:
        if (t->timer)
            --t->timer;
        WANTED(t) = 8;
        if (!--t->target_type)
            ++t->group;
        break;
    case 8:
        if (turned(t, 4) == 64) {
            ++t->group;
            WANTED(t) = 40;
            t->target_type = 70;
        }
        break;
    case 9:
        if (broken && !--runway_wait) {
            runway_wait = 4;
            left = ((uint8_t)~level >> 2 & 3) + 1;
            if (t->health < left) {
                destroy(t);
                return 0;
            }
            t->health -= left;
        }
        if (!--t->target_type) {
            ++t->group;
            t->target_type = 5;
        }
        break;
    case 10:
        --t->pitch;
        if (!--t->target_type) {
            t->group = 0;
            t->side &= ~BUSY;
        }
        break;
    }
    return 1;
}

static void runway(thing_t *t)
{
    static uint8_t phase, whole;

    phase = t->group & 15;
    if (phase > 10)
        return;
    level = phase_mark[phase];
    whole = phase == 10 || runway_whole();
    if (!whole) {
        if (phase < 3) {
            t->side &= ~BUSY;
            t->group = 0;
            t->pitch = -2;
            forward(t);
            return;
        }
        if (phase == 3 || phase == 8 ? !(level & 15) : phase < 8 && level & LEVEL_BROKEN) {
            destroy(t);
            return;
        }
    }
    if (phase < 3)
        come_down(t, phase);
    else if (phase < 7)
        to_stand(t, phase);
    else if (!take_off(t, phase, !whole))
        return;
    forward(t);
}

/* --- Manta ------------------------------------------------------------- */

#define ON_LIFT 170                     /* the timer, when the lift is up */

static void manta_returns(thing_t *t)
{
    static uint8_t angle, speed;

    angle = bearing_home(t, TO_CARRIER);
    if (near_thing(t, HOME, 250)) {
        if (near_thing(t, HOME, 20)) {
            arrive(t, MANTA_STATES);
            return;
        }
        other = CARRIER;
        speed = size8(CARRIER->speed) + 5;
    } else
        speed = near_thing(t, HOME, 5000) ? 20 : 90;
    WANTED(t) = speed;
    steer(t, angle);
    climb(t, 250);
    forward(t);
}

static void manta_goes_down(thing_t *t)
{
    static int16_t height;
    static uint8_t head;
    static int8_t turn, pitch;

    if (!carrier_fit()) {
        abort_return(t);
        return;
    }
    t->speed = 0;
    WANTED(t) = 0;
    height = t->height;
    head = HEAD(t);
    turn = t->turn;
    pitch = t->pitch;
    on_deck(t);
    t->pitch = less(pitch);
    t->turn = less(turn);
    if (head != HEAD(CARRIER))
        HEAD(t) = head - sign((int8_t)(head - HEAD(CARRIER)));
    else if ((uint16_t)height < 158) {
        t->state = 0;
        t->timer = 90;
        return;
    } else
        height -= 10;
    t->height = height;
}

void manta(thing_t *t)
{
    static uint8_t state;

    state = t->state & 15;
    if (!state) {
        if (t->timer < ON_LIFT)
            t->timer += 5;
        on_deck(t);
        return;
    }
    radio(t, 13000, 17000);
    camera_follows(t);
    if (state == 1) {
        forward(t);
        if (!--t->timer) {
            t->state = 2;
            t->timer = 4;
            *status_of(t) = 2;
        }
        return;
    }
    burn_fuel(t);
    switch (state) {
    case 2:
        forward(t);
        if (--t->timer)
            t->pitch -= 3;
        else {
            t->state = 3;
            t->side &= ~BUSY;
        }
        break;
    case 3:
        if (!(t->side & AUTOPILOT)) {
            if (t->b23 < 20)
                WANTED(t) = 20;
            runway_start(t);
            forward(t);
        } else if (t->group & 0x80)
            runway(t);
        else if (follow_order(t))
            forward(t);
        else
            step(t);
        break;
    case 4:
        manta_returns(t);
        break;
    case 5:
        manta_goes_down(t);
        break;
    default:                            /* it falls */
        WANTED(t) = 127;
        t->pitch += 6 * sign((int8_t)(64 - t->pitch));
        t->turn -= 2 * sign(t->turn);
        forward(t);
    }
}

/* --- Walrus ------------------------------------------------------------ */

#define SEA_SPEED 16

static void drive(thing_t *t)
{
    if (t->speed >= SEA_SPEED && !over_land(t))
        speed_limit(t, SEA_SPEED);
    forward(t);
}

static void walrus_returns(thing_t *t)
{
    static uint8_t angle, speed;

    angle = bearing_home(t, TO_DOCK);
    if (near_thing(t, HOME, 150)) {
        t->side |= HOLDS;
        if (near_thing(t, HOME, 15)) {
            arrive(t, WALRUS_STATES);
            return;
        }
        other = CARRIER;
        speed = size8(CARRIER->speed) + 3;
        if (speed > 23)
            speed = 23;
    } else
        speed = near_thing(t, HOME, 1000) ? 12 : 24;
    WANTED(t) = speed;
    steer(t, angle);
    drive(t);
}

static void walrus_docks(thing_t *t)
{
    static uint8_t head;
    static int8_t error;

    if (!carrier_fit()) {
        abort_return(t);
        return;
    }
    head = HEAD(t);
    t->speed = 0;
    WANTED(t) = 0;
    in_dock(t);
    other = CARRIER;
    error = (int8_t)(head - HEAD(CARRIER) + 128);
    if (error) {
        HEAD(t) = head - sign(error);
        return;
    }
    t->state = 0;
    t->flags |= GONE;
    DOCK_DOOR = 0;
}

void walrus(thing_t *t)
{
    static uint8_t state;

    t->side &= ~HOLDS;
    state = t->state & 15;
    if (!state) {
        in_dock(t);
        return;
    }
    radio(t, 9000, 12000);
    camera_follows(t);
    if (state == 1) {
        if (--t->timer) {
            in_dock(t);
            return;
        }
        t->state = 2;
        t->timer = 10;
        t->flags &= ~GONE;
        *status_of(t) = 2;
        DOCK_DOOR = 15;
        message(TEXT_OUT);
        return;
    }
    burn_fuel(t);
    switch (state) {
    case 2:
        drive(t);
        if (!--t->timer) {
            t->state = 3;
            t->side &= ~BUSY;
        }
        break;
    case 3:
        if (t->side & AUTOPILOT)
            follow_order(t);
        drive(t);
        break;
    case 4:
        walrus_returns(t);
        break;
    case 5:
        walrus_docks(t);
        break;
    default:
        if (!(t->b22 & 1)) {
            destroy(t);
            return;
        }
        if (t->speed) {
            WANTED(t) = 0;
            forward(t);
        }
    }
}

/* --- the defence drones ------------------------------------------------ */

#define DOCK_AWAY 32                    /* a drone starts this far behind the carrier, in units of 32 */

/* The eighths of the ring around the carrier: 0 ahead on the left, 1 ahead, 2 ahead on the right, 3 right,
 * 4 behind on the right, 5 behind, 6 behind on the left, 7 left. */
static uint8_t zone(int8_t left, int8_t ahead)
{
    if (size8(left) < 20)
        return ahead < 0 ? 5 : 1;
    if (left < 0) {
        if (size8(ahead) < 36)
            return 3;
        return ahead < 0 ? 4 : 2;
    }
    if (size8(ahead) < 36)
        return 7;
    return ahead < 0 ? 6 : 0;
}

/* Even: 0 back, 2 forward. Odd: 1 to the right, 3 to the left. */
static const uint8_t one_way[4] = { 1, 0, 3, 2 };       /* zones 0 1, 2 3, 4 5, 6 7 */
static const uint8_t other_way[4] = { 0, 3, 2, 1 };     /* zones 7 0, 1 2, 3 4, 5 6 */

static void drone_place(thing_t *t, int8_t left, int8_t ahead)
{
    static int8_t sine, cosine;

    sines(-CARRIER->heading, &sine, &cosine);
    place_put(&t->x, place(&CARRIER->x) - (product(cosine, left) + product(sine, ahead)) * 32);
    place_put(&t->y, place(&CARRIER->y) + (product(cosine, ahead) - product(sine, left)) * 32);
    if (over_land(t))
        destroy(t);
}

void drone(thing_t *t)
{
    static uint8_t number, from, to, away, turn;
    static int8_t left, ahead, to_left, to_ahead;
    int8_t *at;

    other = CARRIER;
    if (!t->state) {
        number = t->side & 1 ? 1 : 2;
        at = (int8_t *)DRONE_PLACE(number);
        at[0] = 0;
        at[1] = -DOCK_AWAY;
        t->state = 1;
        t->timer = 0;
        drone_place(t, 0, -DOCK_AWAY);
        return;
    }
    number = t->side & 2 ? 2 : 1;
    at = (int8_t *)DRONE_PLACE(number);
    t->heading = CARRIER->heading;
    away = 6 * ((t->side & 3) ^ 3);
    left = at[0];
    ahead = at[1];
    if (DRONE_STATE(number) == 1) {
        if (t->state == 1) {            /* it goes out */
            if (t->timer < away)
                ++t->timer;
            else
                t->state = 2;
            goto on_the_line;
        }
        to_left = (int8_t)DRONE_WANTED(number)[0];
        to_ahead = (int8_t)DRONE_WANTED(number)[1];
        if (left == to_left && ahead == to_ahead) {
            drone_place(t, left, ahead);
            return;
        }
    } else {
        if (t->state != 1) {
            to_left = 0;
            to_ahead = -(away + DOCK_AWAY);
            if (left != to_left || ahead != to_ahead)
                goto on_the_ring;
            t->state = 1;
            t->timer = away;
        }
        if (--t->timer)
            goto on_the_line;
        t->flags &= ~ALIVE;
        if (!--DRONES_OUT)
            DRONE_WARNING = 0;
        DRONE_STATE(t->side & 1 ? 1 : 2) = 0;
        return;
    }
on_the_ring:
    from = zone(left, ahead);
    to = zone(to_left, to_ahead);
    turn = (to - from) & 7;
    if (!turn) {
        left += sign((int8_t)(to_left - left));
        ahead += sign((int8_t)(to_ahead - ahead));
    } else {
        /* along the side of its zone, one way round or the other. It keeps clear of the ship */
        to = turn < 4 ? one_way[from >> 1] : other_way[(uint8_t)(from + 1) >> 1 & 3];
        if (to & 1) {
            if (size8(ahead) < 40)
                ahead += sign(ahead);
            left += to - 2;
        } else {
            if (size8(left) < 24)
                left += sign(left);
            ahead += to - 1;
        }
    }
    at[0] = left;
    at[1] = ahead;
    drone_place(t, left, ahead);
    return;
on_the_line:
    at[0] = 0;
    at[1] = -(int8_t)(t->timer + DOCK_AWAY);
    drone_place(t, 0, at[1]);
}
