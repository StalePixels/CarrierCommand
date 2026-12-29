/* Everything that moves or fights: one step of all things, shots, collisions, damage, the player's
 * vehicles and drones, the fighters and turrets of the islands, how the enemy carrier sails and fires.
 * docs/map.md has the rules. Types, fields and states are described there.
 *
 * It is in BANK_RULES, and the vehicles, the enemy carrier and the machines of the islands in BANK_RULES_3
 * (objects_craft.c, objects_enemy.c). What other banks call has an entry in main memory (objects_main.c)
 * with the same name, which maps the bank for the call. */
#ifndef OBJECTS_H
#define OBJECTS_H

#include "rules/common.h"

/* The files of the bank define this: the names are then those of the bank itself. */
#if defined(OBJECTS_BANK) && !defined(HOST)
#define objects_pass objects_pass_b
#define fire_pass fire_pass_b
#define fire fire_b
#define camera camera_b
#define camera_back camera_back_b
#define step step_b
#define steer steer_b
#define climb climb_b
#define target_lost target_lost_b
#define missile_from missile_from_b
#define destroy destroy_b
#define wreck wreck_b
#endif

/*      Function                                               Original   When */
void objects_pass(void);                                    /* 6:C79C     once a pass; with time lapse 26 steps */
void fire_pass(void);                                       /* 6:FD3E     once a pass, after objects_pass */
void fire(void);                                            /* 6:FD50     the live vehicle fires: also a click in view 2 */
uint8_t camera(void);                                       /* 2:A209     at the start of a pass, on pages from 5 on */
void camera_back(void);                                     /* 2:A31F     before objects_pass */

void step(thing_t *t);                                      /* 6:F3FB     turns and moves, with sea and ground */
void steer(thing_t *t, uint8_t angle);                      /* 6:EB39     its turn, towards a heading */
void climb(thing_t *t, int16_t height);                     /* 6:EBB8     its pitch, towards a height */
uint8_t target_lost(const thing_t *t);                      /* 6:F34D     0: alive, and of the type it was */
thing_t *missile_from(thing_t *t);                          /* 6:FD18     a missile, three steps ahead of t */
void destroy(thing_t *t);                                   /* 6:FB6C     debris, and the record is free */
void wreck(thing_t *t);                                     /* 6:FB06     a building or a carrier, with points */

/* The two arguments of steer and climb, for the way through main memory. */
typedef struct {
    thing_t *t;
    int16_t to;
} turn_t;
void steer_of(turn_t *turn);
void climb_of(turn_t *turn);

/* Results of camera(). */
#define CAMERA_VIEW 0           /* the picture of the world */
#define CAMERA_REPAIR 1         /* no view: the vehicle is under repair */
#define CAMERA_LOST 3           /* no view but noise: 96 random numbers are used */
#define CAMERA_FITTING 4        /* no view: the vehicle is in fitting */
#define CAMERA_NONE 255         /* this page has no view */

/* The game gives these: calls from BANK_RULES into other banks, through main memory. */
uint8_t sight_found(void);      /* seen_sight() of src/view: 1 and SIGHT_THING, SIGHT_TYPE; or 0 */
void eye_from_live(void);       /* seen_eye() of src/view: the live vehicle to EYE */

/* What only a running program knows; a saved game does not have it. In main memory. */
extern uint8_t fuel_wait;       /* 6:CAFB     steps until the carrier uses fuel, 1 at the start of the program */
extern uint8_t runway_wait;     /* 6:D7DC     steps until a broken runway damages a Manta, 1 */
extern point_t landing;         /* 6:D5C0     where a Manta comes down on the runway */
extern uint16_t look_added;     /* 2:A331     what camera() added to the heading of the carrier */

#endif
