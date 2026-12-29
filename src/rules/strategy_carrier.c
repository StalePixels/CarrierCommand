/* The player's side: steering, repair of the carrier and of the vehicles aboard, points. */
#define STRATEGY_BANK
#include "rules/strategy.h"
#include "panel/panel.h"

#define POINTS_BY_TYPE 0xC3CE           /* bank 3: words, from type 1 on */
#define WARNING_CRITICAL (WARNINGS + 23)
#define HUMAN 0x10                      /* byte 25: the stick has the wheel */

uint8_t repair_timer = 10;
uint8_t hangar_timer = 1;

/* A change of a stick value, held between -limit - 1 and limit. The limits differ by one: a fault. */
static int8_t moved(int8_t value, int8_t change, int8_t limit)
{
    value -= change;
    if (value > limit)
        return limit;
    if (value < -limit - 1)
        return -limit;
    return value;
}

void stick_to_vehicle(void)
{
    thing_t *v = THING_AT(LIVE), *missile;
    int8_t dx = STICK_X, dy = STICK_Y, limit = 27;
    uint8_t turret = VIEW == 2, settle = pointer_shown & 1;

    if (GAME_ENDS)
        return;
    if (!settle) {
        if (PAGE == 15 && MISSILE_STEERED == 0xFF) {
            missile = THING_AT(STEERED_AT);
            if (missile->flags & 1 && missile->type == 16) {
                missile->heading += STICK_X * 128;
                missile->pitch -= STICK_Y;
                return;
            }
        }
        if (!turret && !(v->type == 1 ? CARRIER_FUEL_PART | CARRIER_FUEL : v->fuel)) {
            dx = sign(VIEW_TURN);
            dy = 0;
        } else if (!dx && !dy)
            settle = 1;
    }
    if (settle) {
        if (!(v->side & HUMAN) || turret)
            return;
        dx = sign(VIEW_TURN);
        dy = sign(VIEW_PITCH);
    }
    if (v->type == 1 && !turret)
        limit = DRONES_OUT ? 5 : 13;
    if (turret)
        TURRET_TURN = moved(TURRET_TURN, dx, limit);
    else
        VIEW_TURN = moved(VIEW_TURN, dx, limit);
    if (VIEW >= 2)
        VIEW_PITCH = moved(VIEW_PITCH, dy, limit);
}

/* The pointers to the next system stay in their eight bytes. */
#define NEXT_CONDITION(at) (0xBB00 | (((at) + 1) & 7))
#define NEXT_RATE(at) (0xBB08 | (((at) + 1) & 7))

/* Each 50th pass one system gets better: the next damaged one of the highest priority that has one. */
void carrier_repair(void)
{
    static uint16_t at, rate_at;
    static uint8_t left, skill;
    static int8_t rate;

    if (--repair_timer)
        return;
    repair_timer = 50;
    if (CONDITION(0) < 30 || CONDITION(2) < 30)
        warning(WARNING_CRITICAL);
    if (LASER_HEAT && LASER_HEAT <= 128)
        --LASER_HEAT;
    else
        LASER_HEAT = 0;
    at = REPAIR_AT;
    rate_at = REPAIR_RATE_AT;
    for (rate = 2; rate >= 0; --rate)
        for (left = 8; left; --left) {
            if (U8(rate_at) == (uint8_t)rate && U8(at) < 100) {
                skill = CONDITION(7) >> 5 & 3;
                U8(at) += skill == 3 ? 3 : skill + 1;
                if (U8(at) > 100)
                    U8(at) = 100;
                REPAIR_AT = NEXT_CONDITION(at);
                REPAIR_RATE_AT = NEXT_RATE(rate_at);
                return;
            }
            at = NEXT_CONDITION(at);
            rate_at = NEXT_RATE(rate_at);
        }
}

/* Each 20th pass. The states of the Walruses and the Mantas are six bytes in a row, and so is their health. */
void hangar_repair(void)
{
    static uint8_t n;
    uint8_t *state, *health;

    if (--hangar_timer)
        return;
    hangar_timer = 20;
    state = AT(WALRUS_STATES);
    health = AT(WALRUS_HEALTH);
    for (n = 6; n; --n, ++state, ++health)
        if ((*state == 1 || *state == 4) && *health < 100)
            if (++*health >= 76)
                *state = 4;
}

void points_for(thing_t *t)
{
    uint16_t n;

    if (t->type == 1 && !(t->side & 1))
        return;                         /* the player's own carrier */
    n = word_of(PAGE_ORIG_3, POINTS_BY_TYPE - 2 + 2 * t->type);
    if (!n)
        return;
    if (t->type == 1)
        score_add(n);
    else
        score_add_island(n);
}
