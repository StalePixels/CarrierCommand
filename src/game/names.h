/* Names for the bytes of the state that more than one part uses. docs/map.md says what they mean.
 * A part adds its own lines here, and never changes those of another part. */
#ifndef NAMES_H
#define NAMES_H

#include "game/state.h"

/* --- pages ------------------------------------------------------------- */
#define VIEW U8(0xB753)                 /* 0 system, 1 carrier, 2 turret, 3 Walrus, 4 Manta */
#define SUB_PAGE U8(0xB754)             /* 0 to 4 */
#define PAGE U8(0xB755)                 /* 5 * VIEW + SUB_PAGE */
#define SUB_SYSTEM U8(0xB7C7)           /* the last sub-page of view 0 */
#define LAST_SUB(view) U8(0xB8D7 + (view))      /* of views 1 to 4 */

/* --- input ------------------------------------------------------------- */
#define KEY_PAIR 0xB710                 /* pairs of row and mask: left, right, down, up, then these */
#define KEY_FIRE 0xB718
#define KEY_CONTROL 0xB71A
#define KEY_FASTER 0xB71C
#define KEY_SLOWER 0xB71E
#define KEY_STOP 0xB720
#define CLICK_X U8(0xB731)
#define CLICK_Y U8(0xB732)
#define POINTER_X U8(0xB733)
#define POINTER_Y U8(0xB734)
#define STICK_X S8(0xB743)              /* also the speed of the pointer */
#define STICK_Y S8(0xB744)
#define DRAG_X U8(0xB745)
#define DRAG_Y U8(0xB746)
#define DEVICE U8(0xB748)               /* 0 Sinclair, 1 cursor, 2 mouse, 3 Kempston, 4 own keys */
#define STICK_LAST U8(0xB749)
#define STICK_X_WAIT U8(0xB74A)
#define STICK_Y_WAIT U8(0xB74B)
#define LAST_ICON U8(0xB750)
#define FIRE_STATE U8(0xB751)           /* bit 0 a click waits, bit 2 it repeats */
#define CONTROL_STATE U8(0xB752)        /* bit 0 the button is down, bit 1 a map drag waits */
#define CONTROL_HIDES U8(0xB758)        /* CONTROL shows and hides the pointer */
#define MOUSE_LAST_X U8(0xB761)
#define MOUSE_LAST_Y U8(0xB762)
#define CLICK_COLOUR U8(0xB8FC)
#define FIRE_TICKS U8(0xB90C)
#define CLICKS_OFF U8(0xB936)
#define KEY_STATE U8(0xB950)            /* bit 0 a key event, bit 1 a key is down */
#define LAST_KEY U8(0xB951)
#define LAST_KEY_ROW U8(0xB952)
#define LAST_KEY_MASK U8(0xB953)
#define REPEAT_KEY U8(0xB955)
#define REPEAT_WAIT U8(0xB956)
#define TICKS_IN_PASS U8(0xB93B)
#define TICKS U8(0xB93C)

/* --- system pages ------------------------------------------------------ */
#define DISK_STEP U8(0xB764)
#define SURRENDERED U8(0xB93E)
#define NAME_STEP U8(0xB954)
#define NAME_CURSOR U16(0xB9E1)
#define NAME_LENGTH U8(0xBB3A)

/* --- the live vehicle and the lists of vehicles ------------------------ */
#define LIVE U16(0xB8F9)                /* address of its record */
#define VEHICLE_LIVE U8(0xBB4C)
#define CARRIER THING(1)
#define CARRIER_AT 0xBD20
#define UNIT_INDEX U8(0xB943)           /* 0 to 2 */
#define VEHICLES_IN_USE U8(0xBB68)
#define WALRUS_STATES 0xBB77            /* 0 aboard, 1 repair, 2 out, 3 destroyed, 4 fitting */
#define MANTA_STATES 0xBB7A
#define WALRUS_THINGS 0xBB69            /* addresses of their records */
#define MANTA_THINGS 0xBB70
#define WALRUS_PLACES 0xB800            /* 4 bytes a unit: three weapons, weight in 10 kg */
#define MANTA_PLACES 0xB80C
#define VIEW_WALRUS U8(0xBB6F)          /* the unit of page 15, 1 to 3, and so on */
#define VIEW_MANTA U8(0xBB76)
#define MAP_WALRUS U8(0xBB4D)
#define MAP_MANTA U8(0xBB4E)
#define FIT_WALRUS U8(0xBB95)
#define FIT_MANTA U8(0xBB96)
#define LAUNCH_WALRUS U8(0xBB52)
#define LAUNCH_MANTA U8(0xBB51)
#define FIT_WALRUS_ITEM U8(0xBB5C)
#define FIT_MANTA_ITEM U8(0xBB5B)
#define WEAPON_PLACES U16(0xB90E)
#define WEIGHT_LIMIT U8(0xB90D)
#define WEAPON_STOCK 0xBB7D             /* pairs: count, weight in 10 kg */
#define COMMS_WARNING U16(0xB97E)
#define LAUNCH_FOLLOW U8(0xB904)
#define LAUNCH_ANGLE U8(0xB905)
#define FOLLOWED_UNIT U8(0xB9B7)
#define FOLLOW_PASSES U8(0xB9B8)
#define DOCK_DOOR U8(0xB901)
#define WALRUS_SPARES U8(0xBB33)
#define MANTA_SPARES U8(0xBB32)

/* --- orders ------------------------------------------------------------ */
#define ORDER_CARRIER 0xB86C            /* 7 bytes each: order, x, y */
#define ORDER_WALRUS 0xB873
#define ORDER_MANTA 0xB888
#define DESTINATIONS 49                 /* a destination is this far above its order */
#define CARRIER_SPEED_ORDER U8(0xB8EF)
#define MANTA_HEIGHT_ORDER(unit) U16(0xB8DB + 2 * (unit))
#define MANTA_SPEED_ORDER(unit) U8(0xB8E2 + (unit))
#define WALRUS_SPEED_ORDER(unit) U8(0xB8E5 + (unit))

/* --- maps -------------------------------------------------------------- */
#define MAP_IN_USE U16(0xBB59)          /* address: zoom, x, y */
#define MAP_STEP U8(0xB942)
#define MAP_ZOOM U8(0xB944)
#define MAP_X U16(0xB945)
#define MAP_Y U16(0xB947)
#define RESOURCE_MAP U8(0xBB5D)
#define ISLAND_UNDER_CROSS U8(0xB906)
#define ISLANDS_AT 0xBC00               /* 32 of 8 bytes */
#define NEAR_ISLAND U8(0xB908)
#define NEAR_ISLAND_AT U16(0xB95A)
#define STOCKPILE_AT U16(0xBB3B)
#define STOCKPILE_ISLAND U8(0xBB3D)
#define TIME_LAPSE U8(0xB98E)

/* --- stores ------------------------------------------------------------ */
#define STORES_LIST U8(0xB8DC)          /* 0 to 4 */
#define STOCKPILE 0xB818                /* 19 items each */
#define PRODUCTION 0xB82B
#define PRIORITY 0xB83E
#define ITEMS 19
#define PRODUCTION_ITEM U8(0xB970)
#define ISLAND_DISTANCE U8(0xB971)
#define WALRUS_FUEL U8(0xBB34)          /* high bytes of the stocks of fuel; low bytes 3 further */
#define MANTA_FUEL U8(0xBB35)
#define CARRIER_FUEL U8(0xBB36)
#define HAMMERHEADS U8(0xBB30)

/* --- the carrier's systems --------------------------------------------- */
#define CONDITION(system) U8(0xBB00 + (system))
#define RADAR_CONDITION CONDITION(1)
#define LIFT_CONDITION CONDITION(5)
#define REPAIR_PRIORITY(system) U8(0xBB08 + (system))
#define REPAIR_PAGE U8(0xB938)
#define DAMAGE_SYSTEM U8(0xB939)
#define REPAIR_LIST U8(0xB93A)
#define LASER_HEAT U8(0xB8F0)
#define LASER_HEADING U16(0xBB4F)
#define MAGNIFICATION U8(0xB8FF)
#define RADAR_RANGE U8(0xB900)

/* --- drones ------------------------------------------------------------ */
#define DRONE U8(0xBB53)                /* 1 or 2 */
#define DRONE_STATE(drone) U8(0xB971 + (drone))         /* 0 aboard, 1 patrol, 2 recall */
#define DRONE_LAUNCH U8(0xB974)
#define DRONES_IN_STORES U8(0xBB31)
#define DRONES_OUT U8(0xB97D)
#define DRONE_PATTERN U8(0xB93D)

/* --- messages, warnings and the score ---------------------------------- */
#define MESSAGE U16(0xB911)             /* address of the text on the message line */
#define MESSAGE_TIME U8(0xB913)
#define SCORE_TEXT 0xB914
#define SCORE_DIGITS 0xB91B
#define SCORE_CHANGED U8(0xB929)
#define SCORE_HIGH_CHANGED U8(0xB92A)
#define SCORE_HIGH U16(0xB92B)
#define SCORE_LOW U16(0xB92D)
#define READOUT_TURN U8(0xB92F)
#define GAME_ENDS U8(0xB990)
#define WARNINGS 0xBB10                 /* 32 ages */

/* --- sound: ticks that are left of an effect --------------------------- */
#define SOUND_ON U8(0xB949)
#define SOUND_REGISTERS 0xB9E4
#define SOUND_CLICK U8(0xB9F2)
#define SOUND_STOPPED U8(0xB9F8)
#define SOUND_THUD U8(0xB9FA)
#define SOUND_ALARM U8(0xB9FD)

/* --- gauges ------------------------------------------------------------ */
#define GAUGES U8(0xB90B)               /* a bit for each: speed, fuel, heat, distance, height, height order, speed order */
#define CLICK_LIST U16(0xB93F)

/* --- the sight --------------------------------------------------------- */
#define SIGHT_X S16(0xB9BB)             /* in the window */
#define SIGHT_Y S16(0xB9BD)
#define SIGHT_THING U16(0xB9BF)         /* address of the record that was tested last */
#define SIGHT_TYPE U8(0xB9C1)

/* --- the rest of the sound: ticks that are left of an effect ----------- */
#define NOISE_PICTURE U8(0xB9E3)        /* the view of a destroyed vehicle */
#define SOUND_HIT U8(0xB9F3)
#define SOUND_EXPLOSION U8(0xB9F4)
#define SOUND_LOCK U8(0xB9F5)
#define SOUND_MISSILE U8(0xB9F6)
#define SOUND_NOISE_LEVEL U8(0xB9F7)    /* the loudest user of noise in this tick */
#define SOUND_FALLING U8(0xB9F9)
#define SOUND_SCRAPE U8(0xB9FB)
#define SOUND_LASER U8(0xB9FC)

/* --- strategy ---------------------------------------------------------- */
#define VIEW_PITCH S8(0xB72C)           /* of the camera, copied to the vehicle after the pass */
#define VIEW_TURN S8(0xB72F)
#define VIEW_TYPE U8(0xB730)
#define RANGE_LIMIT U16(0xB739)         /* the last limit of a test of range */
#define VIEW_READY U8(0xB757)
#define IN_PRODUCTION 0xB851            /* 19 items, as the lists of the stores */
#define CHOICE_WANTED U16(0xB864)       /* the place of CHOICE_ITEM in the four lists */
#define CHOICE_PRIORITY U16(0xB866)
#define CHOICE_MAKING U16(0xB868)
#define CHOICE_STOCK U16(0xB86A)
#define CARRIER_MARK U8(0xB89D)         /* 1: the goal of the carrier is on the map */
#define CARRIER_MARK_POINT 0xB89D       /* as a point: that byte, then a copy of the goal */
#define REPAIR_AT U16(0xB8CE)           /* the next system: address of its condition */
#define REPAIR_RATE_AT U16(0xB8D0)      /* and of its priority */
#define WALRUS_TANKS 0xB8D2
#define MANTA_TANKS 0xB8D5
#define WALRUS_SPEED_ORDERS 0xB8E6
#define MANTA_SPEED_ORDERS 0xB8E3
#define PRODUCTION_ISLAND U8(0xB8E9)    /* counts on over 255; the low 5 bits are the island */
#define BUILDING U8(0xB8EA)             /* an island of the player took a step: no production */
#define DISPATCH_ISLAND U8(0xB8EB)
#define SUPPLY_DRONE U8(0xB8ED)
#define CHOICE_ITEM U8(0xB8EE)
#define TURRET_TURN S8(0xB8FB)
#define ENEMY_NEAREST_AT U16(0xB95C)
#define HOME_POINT 0xB980               /* where a vehicle comes back to: a copy of the carrier's record */
#define SUPPLY_WAIT U8(0xB98D)
#define WALRUS_HEALTH 0xB993            /* of the vehicles aboard */
#define ENEMY_ISLAND U8(0xB999)
#define ENEMY_GOAL_POINT 0xB999         /* as a point: that byte, then the place of the goal */
#define ENEMY_FROM_XY 0xB9A0
#define ENEMY_VISITS U8(0xB9A6)
#define ENEMY_GOAL U8(0xB9A7)
#define ENEMY_CHOICES 0xB9A8            /* three pairs: flags of an island, its number */
#define ENEMY_COUNT(type) U8(0xB9AE + (type))
#define ENEMY_MATERIAL_COUNT U8(0xB9B2)
#define ENEMY_MATERIAL_ISLAND U8(0xB9B3)
#define ENEMY_MATERIAL_TIMER U8(0xB9B4)
#define FIGHTERS U8(0xB9B6)
#define MISSILE_STEERED U8(0xB9B9)      /* 255: the stick steers the missile at STEERED_AT */
#define STEERED_AT U16(0xB9CA)
#define WORKS_AT 0xBA00                 /* 32 of 4 bytes */
#define SUPPLY_AT 0xBA80                /* 16 of 4 bytes */
#define CARRIER_FUEL_PART U8(0xBB39)
#define ENEMY_MAKE_TIMER U16(0xBB97)
#define ENEMY_MISSILES U8(0xBB99)
#define ENEMY_MANTAS U8(0xBB9A)
#define ENEMY_LAUNCH_TIMER U8(0xBB9B)
#define ENEMY_MANTAS_OUT U8(0xBB9C)
#define ENEMY_DECK_SHUT U8(0xBBA6)
#define NEAREST_POINT 0xBBB7            /* as a point: the island nearest to the enemy carrier */
#define FLEE_STEP U8(0xBBBE)
#define FLEE_ISLAND U8(0xBBBF)
#define ENEMY_CARRIER THING(4)
#define ENEMY_SEEN U8(0xBD94)           /* byte 20 of its record, which the view writes */
#define SOUND_SCRAPE U8(0xB9FB)

/* --- the front --------------------------------------------------------- */
#define SAVE_NAME 0xB73B                /* 8 bytes, filled with 0 */
#define OVER_COUNT U8(0xB7C6)           /* passes that are left of the box at the end of a game */
#define DEFINE_STEP U8(0xB937)          /* 0 the options, 1 the keys are shown, 2 the player defines them */
#define KEY_PLACE U16(0xB952)           /* the row of LAST_KEY (0xB952), then its mask: a pair as at KEY_PAIR */
#define NAME_TEXT 0xB9D7                /* the name that is typed, its cursor and a 0 */

#endif
