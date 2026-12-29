/* What the files of the things share. */
#ifndef OBJECTS_IN_H
#define OBJECTS_IN_H

/* The names of the functions that have an entry in main memory are other ones inside their bank.
 * OBJECTS_SECOND is for the files of BANK_RULES_3, OBJECTS_MAIN for main memory. */
#ifndef HOST
#ifdef OBJECTS_SECOND
#define RULES_BANK 33
#define manta manta_b
#define walrus walrus_b
#define drone drone_b
#define defence_building defence_building_b
#define fighter fighter_b
#define turret turret_b
#define enemy_carrier enemy_carrier_b
#elif !defined(OBJECTS_MAIN)
#define OBJECTS_BANK
#define RULES_BANK 31
#define step_straight step_straight_b
#define step_free step_free_b
#define aim_pitch aim_pitch_b
#endif
#endif
#include "rules/objects.h"
#include "rules/strategy.h"
#include "rules/helpers.h"
#include "panel/panel.h"

/* Types. */
#define CARRIER_TYPE 1
#define VOLCANO 2
#define CENTRE 3
#define DEFENCE 4
#define FACTORY 6
#define DEBRIS 8
#define DRONE_1 9
#define MANTA 10
#define ENEMY_MANTA 11
#define WALRUS 12
#define LASER 13
#define DRONE_2 14
#define TURRET 15
#define MISSILE 16
#define BOMB 17
#define VIRUS 18
#define POD 19
#define FIGHTER 20

/* Bits of `flags`. */
#define ALIVE 1
#define GONE 2                          /* a building that is not there, a Walrus in the dock */
#define FLIES 8
#define OF_ISLAND 16

/* Bits of `side` of a vehicle. */
#define NUMBER(t) ((t)->side & 3)       /* 1 to 3 */
#define LEVELS 0x10
#define AUTOPILOT 0x20
#define BUSY 0x40                       /* it launches, lands or follows an order: no control */
#define HOLDS 0x80

#define HEAD(t) (((uint8_t *)&(t)->heading)[1])                 /* 256 to a circle */
#define HEAD_LOW(t) (((uint8_t *)&(t)->heading)[0])
#define HEIGHT_LOW(t) (((uint8_t *)&(t)->height)[0])
#define WANTED(t) (*(int8_t *)&(t)->b23)                        /* the ordered speed */
#define TARGET_AT(t) (*(uint16_t *)&(t)->b22)
#define TARGET(t) THING_AT(TARGET_AT(t))

#define COMMAND_CENTRE THING(2)
#define BUILDING_2 THING(3)
#define HOME ((thing_t *)AT(HOME_POINT))
#define EYE_THING ((thing_t *)AT(0xB723))
#define NEAR_LEVEL(n) U8(NEAR_ISLAND_AT + 3 + (n))      /* 0 centre, 1 building, 2 runway */
#define LEVEL_FULL 0x80
#define LEVEL_BROKEN 0x40
#define HAS_RUNWAY 0x20                 /* in level 0 */
#define COMPLETE 0x20                   /* in level 2: nothing to repair, the turrets stand */

/* More names of the state. */
#define LASER_POWER U8(0xB737)
#define POD_KIND U8(0xB738)
#define FLASH U8(0xB7C5)
#define FIGHTER_WAIT U8(0xB9B5)
#define MARKED_PAGE U8(0xB9BA)
#define TARGET_HIGH U8(0xB9C0)
#define WALRUS_SHOTS(n) U8(0xB9D3 + (n))
#define FUEL_MESSAGE U8(0xB98F)
#define ENEMY_REPAIR U8(0xBB9D)
#define DRONE_AT(n) U16(0xB969 + 2 * (n))
#define DRONE_PLACE(n) (AT(0xB973 + 2 * (n)))           /* to the left, forward */
#define DRONE_WANTED(n) (AT(0xB977 + 2 * (n)))
#define EYE_WRITTEN U8(0xB959)
#define PITCH_SINES U16(0xB930)         /* sine and cosine of the last thing that moved */
#define HEAD_SINES U16(0xB932)
#define DRONE_WARNING U8(0xBB28)

/* objects_main.c, in main memory */
extern thing_t *other;                  /* a register of the original: lands() in objects_enemy.c */
void gain_speed(thing_t *t);
void speed_limit(thing_t *t, uint8_t limit);

/* objects_move.c. The speed of a thing along the axes, in a step. */
extern int16_t speed_x, speed_y, fall;
void velocity(const thing_t *t);
void move_level(thing_t *t);            /* by speed_x and speed_y */
void step_straight(thing_t *t);         /* step() without the turn */
uint8_t step_free(thing_t *t);          /* no turn, no ground. 1: it is below the sea */
uint8_t aim_pitch(const thing_t *t, const thing_t *target, uint8_t borrow);
int8_t accelerate_fall(int8_t speed);
#define CARRY_OF(a, b) ((uint8_t)((uint16_t)(uint8_t)(a) + (uint8_t)(b) > 255))
typedef struct {
    const thing_t *t, *target;
    uint8_t borrow;
} aim_t;                                /* the arguments of aim_pitch, for the way through main memory */
uint8_t aim_pitch_of(aim_t *aim);

/* objects_fight.c */
extern uint8_t mark;                    /* second result of damage_of(): it is no plain shot */
uint8_t damage_of(const thing_t *t);
void collide(thing_t *t, uint8_t number);
void alarm_island(void);
void missile_lands(const thing_t *t);
void all_islands_won(void);

/* objects_craft.c and the others: one step of each type */
void manta(thing_t *t);
void walrus(thing_t *t);
void drone(thing_t *t);
void defence_building(void);
void fighter(thing_t *t);
void turret(thing_t *t);
void enemy_carrier(thing_t *t);
void debris(thing_t *t);
void laser(thing_t *t, uint8_t number);
void missile(thing_t *t, uint8_t number);
void bomb(thing_t *t);
void virus(thing_t *t);
void pod(thing_t *t);

#endif
