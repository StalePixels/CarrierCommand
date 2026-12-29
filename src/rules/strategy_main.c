/* The entries of the strategy in main memory: each maps its bank for the call. */
#include "rules/strategy.h"

uint16_t two_found[2];

#ifndef HOST
#include "mem/mem.h"

#define BANK SP_BANK16(BANK_RULES_2)

#define PLAIN(name) \
    void name##_b(void); \
    void name(void) { sp_far16((sp_far16_fn_t)name##_b, BANK); }
#define WITH_THING(name) \
    void name##_b(thing_t *t); \
    void name(thing_t *t) { sp_far16_ptr((sp_far16_ptr_fn_t)name##_b, t, BANK); }

PLAIN(start_strategic)
PLAIN(start_action)
PLAIN(stick_to_vehicle)
PLAIN(islands_pass)
PLAIN(hangar_repair)
PLAIN(carrier_repair)
WITH_THING(points_for)
WITH_THING(enemy_manta)
WITH_THING(thing_gone)
WITH_THING(enemy_products)
WITH_THING(range_level)
WITH_THING(volcano)
WITH_THING(enemy_arrives)
WITH_THING(enemy_chooses)
WITH_THING(enemy_flees)

/* A result of 8 bits is in L, and sp_far16 gives back HL. */
uint8_t find_two_b(uint8_t type);
uint8_t find_two(uint8_t type)
{
    return (uint8_t)(uint16_t)sp_far16_u8((sp_far16_u8_fn_t)find_two_b, type, BANK);
}

void turrets_rise_b(uint8_t island);
void turrets_rise(uint8_t island)
{
    sp_far16_u8((sp_far16_u8_fn_t)turrets_rise_b, island, BANK);
}

uint8_t friendly_islands_b(void);
uint8_t friendly_islands(void)
{
    return (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)friendly_islands_b, BANK);
}

typedef struct {
    const thing_t *hunter;
    uint16_t range;
} hunt_t;

thing_t *random_target_b(const thing_t *hunter, uint16_t range);
thing_t *random_target_of(hunt_t *h);
thing_t *random_target(const thing_t *hunter, uint16_t range)
{
    static hunt_t h;

    h.hunter = hunter;
    h.range = range;
    return (thing_t *)sp_far16_ptr((sp_far16_ptr_fn_t)random_target_of, &h, BANK);
}
#endif
