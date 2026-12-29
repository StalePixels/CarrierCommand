/* The same passes on the Next and on the computer. */
#include <string.h>

extern uint8_t rnd_byte;
static uint16_t next_count;

static void next_start(void)
{
    thing_t *t = THING(6);

    memset(AT(STATE_AT), 0, 0x100);     /* the start of a game leaves this part */
    rnd_byte = 77;
    start_action();
    next_count = 0;
    /* an enemy Manta at the player's carrier */
    *t = *CARRIER;
    t->flags = 9;
    t->height = 150;
    t->type = 11;
    t->fuel = 100;
    t->side = 2;
    t->state = 0;
    t->timer = 0;
    t->fuel_timer = 20;
    t->group = 0;
    t->health = 50;
    t->target_type = 1;
    *(uint16_t *)&t->b22 = CARRIER_AT;
}

static void next_pass(void)
{
    thing_t *enemy = ENEMY_CARRIER, *t = THING(6);
    uint8_t n;

    rnd_byte += 91;
    ++next_count;
    if (!(next_count & 63)) {
        n = (uint8_t)(next_count >> 6) % ITEMS;
        ++U8(PRODUCTION + n);
        U8(PRIORITY + n) = n & 1;
        CONDITION(n & 7) >>= 1;
        if (enemy->state == 4)
            enemy_arrives(enemy);
        else if (enemy->state == 6)
            enemy_flees(enemy);
        else {
            enemy_chooses(enemy);
            place_put(&enemy->x, place(&POINT_AT(ENEMY_GOAL_POINT)->x) + 500);
            place_put(&enemy->y, place(&POINT_AT(ENEMY_GOAL_POINT)->y));
            enemy->state = next_count & 64 ? 4 : 6;
            FLEE_STEP = 0;
        }
    }
    carrier_repair();
    range_level(enemy);
    if (t->flags & 1 && t->type == 11)
        enemy_manta(t);
    volcano(THING(2));
    islands_pass();
    hangar_repair();
    for (n = 7; n != 22; ++n)
        THING(n)->flags = 0;
    GAME_ENDS = 0;
}
