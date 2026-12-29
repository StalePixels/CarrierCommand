#include "rules/helpers.h"
#include "game/names.h"
#include "game/rnd.h"
#include "panel/panel.h"

#define FIRST_FREE 5
#define LAST_FREE 21

/* The record of a type with the largest age, or 0. */
static thing_t *oldest(uint8_t type)
{
    thing_t *t = THING(FIRST_FREE), *found = 0;
    static uint8_t left, age;

    age = 0;
    for (left = LAST_FREE - FIRST_FREE + 1; left; --left, ++t)
        if (t->type == type && t->timer > age) {
            age = t->timer;
            found = t;
        }
    return found;
}

thing_t *thing_free(void)
{
    thing_t *t = THING(FIRST_FREE);
    static uint8_t left;

    for (left = LAST_FREE - FIRST_FREE + 1; left; --left, ++t)
        if (!(t->flags & 1))
            return t;
    if ((t = oldest(8)) || (t = oldest(13)))
        return t;
    return THING(LAST_FREE);
}

void thing_setup(thing_t *t, uint8_t type, uint8_t value, uint8_t island, thing_t *by) CALLEE
{
    int8_t speed;

    t->type = type;
    t->flags = 1;
    t->side = 0;
    t->group = 0;
    switch (type) {
    case 8:                             /* debris */
        t->flags = 9;
        t->timer = 1;
        if (t->height < 0)
            t->height = 0;
        break;
    case 9:                             /* drones */
    case 14:
        t->state = 0;
        t->side = value;
        t->height = 35;
        t->health = 250;
        break;
    /* Manta, Walrus. The caller sets the real health. The number of the unit counts by its low two bits: with all
     * records in use, a shot of the original can get one of these types and a number that is no unit. */
    case 10:
    case 12:
        t->side = value | 0x60;
        t->state = 0;
        t->speed = 0;
        t->b23 = 0;
        if (type == 10) {
            t->flags = 9;
            t->health = 1;
            U8(ORDER_MANTA + (uint8_t)(7 * ((value & 3) - 1))) = 0;
        } else {
            t->health = 100;
            U8(ORDER_WALRUS + (uint8_t)(7 * ((value & 3) - 1))) = 0;
        }
        break;
    case 11:                            /* the enemy's Manta */
        t->flags = 9;
        t->state = 0;
        t->timer = 0;
        speed = (int8_t)ENEMY_SEEN;     /* a fault: the byte before the speed of the enemy carrier */
        t->speed = (speed < 0 ? 0 : speed) + 8;
        t->pitch = 0;
        t->turn = 0;
        *(uint8_t *)&t->height = 150;   /* the high byte stays */
        t->fuel = 100;
        t->health = 50;
        t->side = (rnd() & 1) + 2;
        t->fuel_timer = 20;
        break;
    case 13:                            /* laser bolt */
        t->flags = 9;
        t->speed = 89;
        t->timer = 0;
        t->state = U8(0xB737);          /* its damage */
        t->group = 0x40;
        t->health = 1;
        break;
    case 15:                            /* turret */
        t->side = value;
        t->height = 20;
        t->state = 0;
        t->timer = 10;
        by->fuel = 5;
        t->group = 0x80;
        *((uint8_t *)&t->heading + 1) = ((value & 3) << 6) + 32;
        t->health = 100;
        break;
    case 16:                            /* missile */
        t->flags = 9;
        t->speed = 75;
        t->timer = 0;
        t->b22 = 0;
        t->b23 = 0;
        t->side = 1;
        t->health = 3;
        break;
    case 17:                            /* bomb */
        t->state = (uint8_t)-10;
        t->timer = 0;
        t->health = 1;
        speed = ((thing_t *)AT(LIVE))->speed + 50;
        t->speed = speed < 0 ? 127 : speed;
        SOUND_THUD = 30;
        break;
    case 18:                            /* virus bomb */
        t->speed = 50;
        t->timer = 0;
        t->health = 1;
        break;
    case 19:                            /* pod */
        t->side = U8(0xB738);           /* its kind */
        t->speed = 30;
        t->heading += 0x4000;
        t->fuel_timer = 50;
        by->timer = 0;
        t->health = 1;
        SOUND_THUD = 30;
        break;
    case 20:                            /* aircraft of an island */
        t->flags = 9;
        t->side = island << 3 | ((value & 1) ^ 7);
        t->state = 0;
        t->speed = 20;
        t->health = 30;
        t->fuel_timer = 7;
        t->fuel = 250;
        break;
    }
}

uint8_t carrier_fit(void)
{
    int8_t turn = CARRIER->turn;

    if (CARRIER->speed < 0)
        message(0xDE8D);
    else if (CARRIER->speed >= 13)
        message(0xDE99);
    else if (turn >= 3 || turn <= -3)
        message(0xDE9D);
    else
        return 1;
    return 0;
}

/* One unit is 32/256 of a unit of the stock. More than 0x63FF in the stock is lost: a fault of the original. */
void fuel_move(uint8_t *level, int8_t change) CALLEE
{
    uint8_t *stock = VIEW == 3 ? AT(0xBB34) : AT(0xBB35);
    int16_t have = stock[0] << 8 | stock[3], used = (int16_t)change * 32, rest = have - used;

    if (rest < 0) {
        used = have;
        rest = 0;
    }
    if (rest > 0x63FF)
        rest = 0x63FF;
    stock[0] = rest >> 8;
    stock[3] = (uint8_t)rest;
    *level += (uint8_t)(used >> 5);
}
