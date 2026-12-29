/* The things of the rules, for code outside their bank: in main memory. */
#define OBJECTS_MAIN
#include "rules/objects_in.h"

uint8_t fuel_wait = 1, runway_wait = 1;
point_t landing;
uint16_t look_added;
thing_t *other;

void gain_speed(thing_t *t)
{
    int8_t more = WANTED(t) - t->speed;

    if (more)
        t->speed += more < 0 ? -1 : 1;
}

void speed_limit(thing_t *t, uint8_t limit)
{
    if (t->speed >= (int8_t)limit && WANTED(t) >= (int8_t)limit)
        t->speed -= 2;
}

#ifndef HOST
#include "mem/mem.h"

#define BANK SP_BANK16(BANK_RULES)
#define BANK_2 SP_BANK16(BANK_RULES_3)

#define PLAIN(name) \
    void name##_b(void); \
    void name(void) { sp_far16((sp_far16_fn_t)name##_b, BANK); }
#define WITH_THING(name) \
    void name##_b(thing_t *t); \
    void name(thing_t *t) { sp_far16_ptr((sp_far16_ptr_fn_t)name##_b, t, BANK); }
#define WITH_THING_2(name) \
    void name##_b(thing_t *t); \
    void name(thing_t *t) { sp_far16_ptr((sp_far16_ptr_fn_t)name##_b, t, BANK_2); }

PLAIN(objects_pass)
PLAIN(fire_pass)
PLAIN(fire)
PLAIN(camera_back)
WITH_THING(step)
WITH_THING(destroy)
WITH_THING(wreck)
WITH_THING(step_straight)
WITH_THING_2(manta)
WITH_THING_2(walrus)
WITH_THING_2(drone)
WITH_THING_2(fighter)
WITH_THING_2(turret)
WITH_THING_2(enemy_carrier)

void defence_building_b(void);
void defence_building(void)
{
    sp_far16((sp_far16_fn_t)defence_building_b, BANK_2);
}

/* A result of 8 bits is in L, and sp_far16 gives back HL. */
uint8_t camera_b(void);
uint8_t camera(void)
{
    return (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)camera_b, BANK);
}

uint8_t target_lost_b(const thing_t *t);
uint8_t target_lost(const thing_t *t)
{
    return (uint8_t)(uint16_t)sp_far16_ptr((sp_far16_ptr_fn_t)target_lost_b, (void *)t, BANK);
}

uint8_t step_free_b(thing_t *t);
uint8_t step_free(thing_t *t)
{
    return (uint8_t)(uint16_t)sp_far16_ptr((sp_far16_ptr_fn_t)step_free_b, t, BANK);
}

thing_t *missile_from_b(thing_t *t);
thing_t *missile_from(thing_t *t)
{
    return (thing_t *)sp_far16_ptr((sp_far16_ptr_fn_t)missile_from_b, t, BANK);
}

/* More arguments go in one record. */
uint8_t aim_pitch(const thing_t *t, const thing_t *target, uint8_t borrow)
{
    static aim_t aim;

    aim.t = t;
    aim.target = target;
    aim.borrow = borrow;
    return (uint8_t)(uint16_t)sp_far16_ptr((sp_far16_ptr_fn_t)aim_pitch_of, &aim, BANK);
}

void steer(thing_t *t, uint8_t angle)
{
    static turn_t turn;

    turn.t = t;
    turn.to = angle;
    sp_far16_ptr((sp_far16_ptr_fn_t)steer_of, &turn, BANK);
}

void climb(thing_t *t, int16_t height)
{
    static turn_t turn;

    turn.t = t;
    turn.to = height;
    sp_far16_ptr((sp_far16_ptr_fn_t)climb_of, &turn, BANK);
}
#endif
