/* The strategy: start of a game, islands, production, supply, repair, the enemy carrier's decisions,
 * the enemy's Mantas, and what else banks 3 and 7 of the original do to the state. docs/map.md has the rules.
 *
 * All of it is in BANK_RULES_2. Code outside that bank calls the same names in main memory
 * (strategy_main.c), which map the bank for the call and put the caller's bank back. */
#ifndef STRATEGY_H
#define STRATEGY_H

#if defined(STRATEGY_BANK) && !defined(HOST)
#define RULES_BANK 32
#endif
#include "rules/common.h"

/* The files of the bank define this: the names are then those of the bank itself. */
#if defined(STRATEGY_BANK) && !defined(HOST)
#define start_strategic start_strategic_b
#define start_action start_action_b
#define stick_to_vehicle stick_to_vehicle_b
#define islands_pass islands_pass_b
#define hangar_repair hangar_repair_b
#define carrier_repair carrier_repair_b
#define points_for points_for_b
#define find_two find_two_b
#define turrets_rise turrets_rise_b
#define random_target random_target_b
#define enemy_manta enemy_manta_b
#define thing_gone thing_gone_b
#define enemy_products enemy_products_b
#define friendly_islands friendly_islands_b
#define range_level range_level_b
#define volcano volcano_b
#define enemy_arrives enemy_arrives_b
#define enemy_chooses enemy_chooses_b
#define enemy_flees enemy_flees_b
#endif

/*      Function                                               Original   When */
void start_strategic(void);                                 /* 3:CA26     key S on the title page */
void start_action(void);                                    /* 3:CA32     key A */
void stick_to_vehicle(void);                                /* 3:D9CF     once a pass, on pages from 5 on */
void islands_pass(void);                                    /* 3:C3F6     after all objects, each step */
void hangar_repair(void);                                   /* 7:CB05     after islands_pass */
void carrier_repair(void);                                  /* 3:D95A     in the step of the player's carrier */
void points_for(thing_t *t);                                /* 3:C3AF     t is destroyed */
uint8_t find_two(uint8_t type);                             /* 3:C758     0, 1 or 2 found: two_found[] */
void turrets_rise(uint8_t island);                          /* 3:C794     two turrets at record 0 */
thing_t *random_target(const thing_t *hunter, uint16_t range);  /* 7:C5E1 range / 256. 0: none */
void enemy_manta(thing_t *t);                               /* 7:C786     type 11 */
void thing_gone(thing_t *t);                                /* 7:C99D     the record is free */
void enemy_products(thing_t *t);                            /* 7:CA93     t is the enemy carrier here and below */
uint8_t friendly_islands(void);                             /* 7:CAF3     how many */
void range_level(thing_t *t);                               /* 7:CB2F */
void volcano(thing_t *t);                                   /* 7:CBAF     type 2 */
void enemy_arrives(thing_t *t);                             /* 7:CC0A     state 4 */
void enemy_chooses(thing_t *t);                             /* 7:CC65     state 1 */
void enemy_flees(thing_t *t);                               /* 7:CD09     state 6 */

/* 3:D7B6: how far the doors of the dock are in the picture, 0 to 12 steps of 8 pixels. */
#define DOCK_DOOR_STEPS() ((DOCK_DOOR & 15) > 12 ? 12 : DOCK_DOOR & 15)

extern uint16_t two_found[2];           /* main memory: addresses of the records of find_two */

/* Timers that a saved game does not have. They go on over a new game, as in the original. */
extern uint8_t build_timer;             /* 3:C4F8, 1 at the start of the program */
extern uint8_t repair_timer;            /* 3:D9CE, 10 */
extern uint8_t hangar_timer;            /* 7:CB2E, 1 */

#endif
