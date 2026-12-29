/* What a click on an icon does, and the entry to a page. docs/map.md has every icon with its number. */
#include <string.h>
#include "panel/panel.h"
#include "panel/inside.h"
#include "panel/ports.h"
#include "draw/draw.h"
#include "game/pages.h"
#include "game/rnd.h"
#include "rules/helpers.h"

#define CELL_OFF 0x70           /* the original's colours of a cell. Bit 6: it can be clicked */
#define CELL_LIT 0x4F
#define CELL_RADAR 0x47
#define CELL_NONE 0x30

void fire(void);                /* rules: the player's shot */

/* --- which unit -------------------------------------------------------- */

#define WALRUS_VIEW (VIEW == 3)

static uint8_t *unit_state(void)
{
    return AT((WALRUS_VIEW ? WALRUS_STATES : MANTA_STATES) + UNIT_INDEX);
}

uint8_t unit_is_there(void)
{
    uint8_t s = *unit_state();

    return s < 4 && !(s & 1);
}

static thing_t *unit_thing(void)
{
    return (thing_t *)AT(U16((WALRUS_VIEW ? WALRUS_THINGS : MANTA_THINGS) + 2 * UNIT_INDEX));
}

/* The destination of the unit, or of the carrier in its own view. */
uint8_t *destination(void)
{
    if (VIEW == 1)
        return AT(ORDER_CARRIER + DESTINATIONS);
    return AT((WALRUS_VIEW ? ORDER_WALRUS : ORDER_MANTA) + DESTINATIONS + 7 * UNIT_INDEX);
}

/* The thing that the map page is about, or 0 when it is not outside. */
static thing_t *map_thing(void)
{
    if (VIEW == 1)
        return CARRIER;
    UNIT_INDEX = (VIEW == 3 ? MAP_WALRUS : MAP_MANTA) - 1;
    return unit_is_there() ? unit_thing() : 0;
}

/* --- places on the panel ----------------------------------------------- */

static uint8_t column_icon(uint8_t x, uint8_t y)
{
    static uint8_t icon;

    if (y < 8 || y >= 120)
        return 0;
    icon = 8;
    for (y -= 8; y >= 24; y -= 24)
        ++icon;
    if (y >= 16)
        return 0;
    if (x >= 8 && x < 24)
        return icon;
    if (x >= 232 && x < 248)
        return icon + 5;
    return 0;
}

static uint8_t in_boxes(const uint8_t *p, uint8_t column, uint8_t row)
{
    static uint8_t left, x, y;

    for (left = *p++; left; --left, p += 6) {
        x = column - (p[0] >> 3);
        y = row - (p[1] >> 3);
        if (x < p[2] && y < (p[3] & 127))
            return 1;
    }
    return 0;
}

/* The colour that the original's cell has. */
static uint8_t cell_colour(uint8_t cell)
{
    static uint8_t column, row, icon;
    uint16_t at;

    if (PAGE < 5)
        return CELL_NONE;
    column = cell & 31;
    row = cell >> 5;
    if (PAGE == 5 && column >= 3 && column < 8 && row >= 1 && row < 6)
        return CELL_RADAR;
    at = icon_boxes();
    if (!in_boxes(ORIG(at), column, row)) {
        at = instruments();
        if (!at || !in_boxes(ORIG(at), column, row))
            return CELL_NONE;
    }
    list_map(CLICK_LIST);
    icon = cell_icon(cell);
    return icon && is_lit(icon) ? CELL_LIT : CELL_OFF;
}

/* --- the live vehicle -------------------------------------------------- */

/* The vehicle that was live is a thing in the picture again, but not the carrier, and not a Walrus in the dock. */
static void live_drop(void)
{
    thing_t *t = (thing_t *)AT(LIVE);

    if (!VEHICLE_LIVE)
        return;
    VEHICLE_LIVE = 0;
    if (t->type == 1 || t->type != 10 && !t->state)
        return;
    t->flags &= ~2;
}

static void live_carrier(void)
{
    live_drop();
    LIVE = CARRIER_AT;
    VEHICLE_LIVE = 1;
}

static void read_heading(void)
{
    readout_heading = ((thing_t *)AT(LIVE))->heading;
    if (PAGE == 10)
        readout_heading += LASER_HEADING;
}

static void read_all(void)
{
    thing_t *t = (thing_t *)AT(LIVE);

    readout_blank = 0;
    read_heading();
    readout_x = t->x.high;
    readout_y = t->y.high;
}

/* Each field changes once in 16 passes. */
void panel_readout(void)
{
    thing_t *t = (thing_t *)AT(LIVE);

    ++panel_change;
    ++radar_new;
    if (PAGE == 5 && RADAR_CONDITION < 50)
        radar_noise = rnd();
    if (SUB_PAGE)
        return;
    READOUT_TURN = (READOUT_TURN - 1) & 15;
    if (READOUT_TURN == 0)
        read_heading();
    else if (READOUT_TURN == 5)
        readout_x = t->x.high;
    else if (READOUT_TURN == 10)
        readout_y = t->y.high;
    else
        return;
    readout_blank = 0;
}

/* --- icons 1 to 6: units and weapons ----------------------------------- */

static void unit_view(uint8_t unit)
{
    thing_t *t;
    static uint8_t weapon;

    lights_off(4, 3);
    lights_off(18, 2);
    live_drop();
    UNIT_INDEX = unit - 1;
    if (WALRUS_VIEW)
        VIEW_WALRUS = unit;
    else
        VIEW_MANTA = unit;
    light(unit, 1);
    COMMS_WARNING = 0;
    if (!unit_is_there()) {
        if (*unit_state() == 3)
            readout_blank = 1;
        else {
            LIVE = CARRIER_AT;
            read_all();
        }
        return;
    }
    LIVE = U16((WALRUS_VIEW ? WALRUS_THINGS : MANTA_THINGS) + 2 * UNIT_INDEX);
    t = (thing_t *)AT(LIVE);
    t->flags |= 2;
    VEHICLE_LIVE = 1;
    read_all();
    weapon = t->side >> 2 & 3;
    if (weapon)
        light(3 + weapon, 1);
    lights_steering(t->side);
}

static void unit_icon(uint8_t unit)
{
    static uint8_t walrus;

    walrus = WALRUS_VIEW;
    lights_off(1, 3);
    switch (SUB_PAGE) {
    case 0:
        unit_view(unit);
        return;
    case 1:
        if (walrus)
            MAP_WALRUS = unit;
        else
            MAP_MANTA = unit;
        break;
    case 2:
        if (walrus) {
            FIT_WALRUS = unit;
            WEAPON_PLACES = WALRUS_PLACES - 4 + 4 * unit;
            WEIGHT_LIMIT = 200;
        } else {
            FIT_MANTA = unit;
            WEAPON_PLACES = MANTA_PLACES - 4 + 4 * unit;
            WEIGHT_LIMIT = 75;
        }
        break;
    default:
        FOLLOW_PASSES = 0;
        LAUNCH_FOLLOW = 0;
        if (walrus)
            LAUNCH_WALRUS = unit;
        else
            LAUNCH_MANTA = unit;
    }
    light(unit, 1);
}

/* 1 missile, 2 laser, 3 bomb or pod. */
static uint8_t weapon_kind(uint8_t code)
{
    if (!code)
        return 2;
    return code < (VIEW == 4 ? 2 : 5) ? 3 : 1;
}

static void weapon_icon(uint8_t icon)
{
    thing_t *t = (thing_t *)AT(LIVE);
    const uint8_t *place;
    static uint8_t left, kind;

    lights_off(4, 3);
    UNIT_INDEX = (WALRUS_VIEW ? VIEW_WALRUS : VIEW_MANTA) - 1;
    if (!unit_is_there())
        return;
    kind = icon - 3;
    place = AT((VIEW == 4 ? MANTA_PLACES : WALRUS_PLACES) + 4 * ((t->side & 3) - 1));
    for (left = 3; left; --left, ++place)
        if (*place != 0xFF && weapon_kind(*place) == kind)
            break;
    if (left)
        light(icon, 1);
    else
        kind = 0;
    t->side = (t->side & ~0x0C) | kind << 2;
    lights_steering(t->side);
}

/* All weapons go back to the stores, with no limit to their number. `triple`: one of the three missiles of a triple
 * Assassin is used, so the first triple one comes back as two single ones. */
void weapons_unload(uint8_t triple, thing_t *vehicle) CALLEE
{
    uint8_t *place = AT(WEAPON_PLACES), *stock;
    static uint8_t left, item;

    for (left = 3; left; --left, ++place) {
        if (*place == 0xFF)
            continue;
        item = *place;
        if (!WALRUS_VIEW)
            item += 8;
        if (item == 11 && triple) {
            triple = 0;
            vehicle->side &= ~0x80;
            stock = AT(WEAPON_STOCK + 2 * 10);
            *stock += 2;
            if (*stock > 99)
                *stock = 99;
        } else
            ++U8(WEAPON_STOCK + 2 * item);
        *place = 0xFF;
    }
    *place = 0;
}

/* --- entry to a page --------------------------------------------------- */

static void damage_icon(uint8_t icon);
static void drone_icon(uint8_t icon);

static void stores_icon(uint8_t icon)
{
    STORES_LIST = icon - 56;
    lights_off(56, 5);
    light(icon, 1);
}

static void map_kind_icon(uint8_t icon)
{
    RESOURCE_MAP = icon - 54;
    lights_off(54, 2);
    light(icon, 1);
}

static void entry_step(void)
{
    static uint8_t weapon;

    switch (PAGE) {
    case 5:
        live_carrier();
        read_all();
        lights_steering(CARRIER->side);
        break;
    case 6:
        light(54 + RESOURCE_MAP, 1);
        break;
    case 7:
        if (REPAIR_LIST == 1)
            light(41, 1);
        else
            damage_icon(32 + DAMAGE_SYSTEM);
        break;
    case 8:
        stores_icon(56 + STORES_LIST);
        break;
    case 10:
        live_carrier();
        read_all();
        weapon = CARRIER->side >> 2 & 3;
        if (weapon)
            light(60 + weapon, 1);
        break;
    case 11:
        drone_icon(45 + DRONE);
        break;
    case 15:
        unit_icon(VIEW_WALRUS);
        break;
    case 16:
        unit_icon(MAP_WALRUS);
        break;
    case 17:
        unit_icon(FIT_WALRUS);
        break;
    case 18:
        live_carrier();
        LAUNCH_FOLLOW = 0;
        LAUNCH_ANGLE = 0x80;
        unit_icon(LAUNCH_WALRUS);
        break;
    case 20:
        unit_icon(VIEW_MANTA);
        break;
    case 21:
        unit_icon(MAP_MANTA);
        break;
    case 22:
        unit_icon(FIT_MANTA);
        break;
    case 23:
        live_carrier();
        LAUNCH_FOLLOW = 0;
        LAUNCH_ANGLE = 0;
        unit_icon(LAUNCH_MANTA);
        break;
    }
}

/* The gauges of the pages with sub-page 0 and 1, by 4 * sub-page + view - 1. */
static const uint8_t page_gauges[8] = { 0x0B, 0x04, 0x03, 0x13, 0x40, 0x00, 0x40, 0x60 };

void page_enter(uint8_t sub_page) FASTCALL
{
    static uint8_t page;
    uint16_t at;

    SUB_PAGE = sub_page;
    light(13 + sub_page, 1);
    page = 5 * VIEW + sub_page;
    if (page == PAGE)
        return;
    PAGE = page;
    ++page_new;
    ++panel_change;
    lights_off(1, 7);
    lights_off(18, 48);
    if (page < 5) {
        if (page == 2)
            SURRENDERED = 0;
        else if (page < 2)
            NAME_STEP = 0;
        else
            U8(0xB763) = 0;
        light(17, SOUND_ON);
        CLICK_LIST = 0x8533;
        return;
    }
    at = icon_boxes();
    CLICK_LIST = *(const uint16_t *)(ORIG(at) + 1 + 6 * *ORIG(at));
    if (sub_page < 2)
        GAUGES = page_gauges[4 * sub_page + VIEW - 1];
    entry_step();
}

void *page_open(void *sub_page)
{
    page_enter((uint8_t)(uintptr_t)sub_page);
    return 0;
}

/* --- icons 8 to 17: the columns ---------------------------------------- */

static void view_icon(uint8_t icon)
{
    static uint8_t view;

    view = icon - 8;
    if (view == VIEW)
        return;
    if (!view)
        SUB_SYSTEM = 2;
    lights_off(8, 10);
    light(icon, 1);
    VIEW = view;
    page_enter(view ? LAST_SUB(view) : SUB_SYSTEM);
}

static void sub_page_icon(uint8_t icon)
{
    static uint8_t sub;

    sub = icon - 13;
    if (!VIEW) {
        if (sub == 4) {
            SOUND_ON ^= 1;
            if (SOUND_ON) {
                memset(AT(SOUND_REGISTERS), 0, 14);
                U8(SOUND_REGISTERS + 7) = 0x3F;
            }
            SOUND_STOPPED = SOUND_ON ? 0 : 14;
            light(17, SOUND_ON);
            return;
        }
        if (sub == 3)
            DISK_STEP = 0;
        if (sub == SUB_SYSTEM)
            return;
        SUB_SYSTEM = sub;
    } else {
        if (VIEW == 2 && sub > 1)
            return;
        LAST_SUB(VIEW) = sub;
    }
    lights_off(13, 5);
    page_enter(sub);
}

/* --- icons 18 to 28: steering, maps, the turret ------------------------ */

static void steering_icon(uint8_t icon)
{
    thing_t *t = (thing_t *)AT(LIVE);
    static uint8_t side;

    if (!VEHICLE_LIVE)
        return;
    side = t->side;
    if (side & 0x40) {
        /* It follows an order. Only a Manta on the last leg of its landing can break off. */
        if (icon == 19 && t->type == 10 && t->group & 0x80 && (t->group & 15) == 6) {
            ++t->group;
            t->target_type = 39;
            t->timer = 30;
        }
        return;
    }
    if (icon == 18) {
        if (!(side & 0x10))
            side &= ~0x20;
        side ^= 0x10;
    } else {
        if (!(side & 0x20)) {
            UNIT_INDEX = (WALRUS_VIEW ? VIEW_WALRUS : VIEW_MANTA) - 1;
            *(destination() - DESTINATIONS) = 1;
            side &= ~0x10;
        }
        side ^= 0x20;
    }
    t->side = side;
    lights_steering(side);
}

static void size_icon(uint8_t icon)
{
    uint8_t *size;
    static uint8_t next, sizes;

    U8(0xB903) = icon == 21;
    if (SUB_PAGE == 1) {
        size = AT(MAP_IN_USE);
        sizes = 8;
    } else if (VIEW == 1) {
        size = &RADAR_RANGE;
        sizes = 2;
    } else {
        size = &MAGNIFICATION;
        sizes = 4;
    }
    next = icon == 21 ? *size + 1 : *size - 1;
    if (next < sizes)
        *size = next;
}

static void arrow_icon(uint8_t icon)
{
    int16_t v, *place;
    uint16_t limit;
    int8_t pitch;

    if (SUB_PAGE == 1) {
        v = MAP_STEP << 3;
        if (icon == 23 || icon == 26)
            v = -v;
        if (icon < 25) {
            place = (int16_t *)AT(MAP_IN_USE + 1);
            limit = 0x3000;
        } else {
            place = (int16_t *)AT(MAP_IN_USE + 3);
            limit = 0x1800;
        }
        v += *place;
        if ((uint16_t)(v < 0 ? -v : v) <= limit)
            *place = v;
        return;
    }
    if (icon < 25) {
        v = 0x200 >> MAGNIFICATION;
        LASER_HEADING += icon == 23 ? -v : v;
        U8(0xB8FB) = 0;
        return;
    }
    pitch = CARRIER->pitch + (icon == 25 ? -2 : 2);
    if (pitch < 30 && pitch > -30)
        CARRIER->pitch = pitch;
}

/* The place of a click on a slider: 0 at its foot to 31, or 255 outside. */
static uint8_t slider(void)
{
    uint8_t v = CLICK_Y - 140;

    return v < 32 ? 31 - v : 255;
}

static void speed_slider(void)
{
    thing_t *t = (thing_t *)AT(LIVE);
    static uint8_t v;

    if (!VEHICLE_LIVE || t->side & 0x20)
        return;
    v = slider();
    if (v == 255)
        return;
    if (t->flags & 8)
        v <<= 2;
    else {
        v -= 8;
        if (VIEW == 1)
            v <<= 1;
    }
    t->b23 = v;
}

static void middle_icon(void)
{
    if (PAGE == 10)
        fire();
    else
        memset(AT(MAP_IN_USE), 0, 5);
}

/* --- icons 29 to 31: the fitting bay ----------------------------------- */

/* The lift is not tested for icon 29, although it uses it: a fault of the original. */
static void fitting_icon(uint8_t icon)
{
    uint8_t *states, *state;
    thing_t *t;
    static uint8_t unit, walrus, n;

    if (icon != 29 && VIEW == 4 && LIFT_CONDITION < 50) {
        message(0xE09D);
        return;
    }
    walrus = WALRUS_VIEW;
    unit = walrus ? FIT_WALRUS : FIT_MANTA;
    states = AT(walrus ? WALRUS_STATES : MANTA_STATES);
    state = states + unit - 1;

    if (icon == 29) {
        if (*state != 4)
            message(0xE0B4);
        else if (!states[0] || !states[1] || !states[2])
            message(walrus ? 0xDEF8 : 0xDF01);
        else if (VEHICLES_IN_USE == 4)
            message(0xDEE4);
        else {
            ++VEHICLES_IN_USE;
            *state = 0;
            t = thing_free();
            memcpy(t, CARRIER, 12);
            U16((walrus ? WALRUS_THINGS : MANTA_THINGS) - 2 + 2 * unit) = THINGS_AT + ((uint8_t *)t - (uint8_t *)THING(0));
            thing_setup(t, walrus ? 12 : 10, unit, 0, t);
            if (walrus) {
                t->health = U8(0xB992 + unit);
                U8(0xB9D3 + unit) = 40;         /* laser shots */
                t->b22 &= ~1;
                t->flags |= 2;
                n = U8(0xB8D1 + unit);
            } else {
                t->timer = 0xAA;                /* the way of the lift */
                t->health = U8(0xB995 + unit);
                n = U8(0xB8D4 + unit);
            }
            t->fuel = n > 31 ? 255 : n << 3;
            t->fuel_timer = 10;
        }
        return;
    }
    if (icon == 30) {
        UNIT_INDEX = unit - 1;
        t = unit_thing();
        if (*state || t->state) {
            message(0xE04A);
            return;
        }
        n = t->flags & 8;
        U8((n ? 0xB995 : 0xB992) + unit) = t->health;
        *state = t->health < 75 ? 1 : 4;
        t->flags &= ~1;
        U8((n ? 0xB8D4 : 0xB8D1) + unit) = t->fuel >> 3;
        --VEHICLES_IN_USE;
        weapons_unload(t->side & 0x80, t);
        message(0xDF0A);
        return;
    }
    if (*state != 3) {
        message(0xDF15);
        return;
    }
    state = walrus ? &WALRUS_SPARES : &MANTA_SPARES;
    if (!*state) {
        message(0xDF19);
        return;
    }
    --*state;
    states[unit - 1] = 4;
    state = AT((walrus ? 0xBB18 : 0xBB0F) + unit);      /* its warnings */
    for (n = walrus ? 4 : 3; n; --n, state += 3)
        *state = 0;
    U8((walrus ? 0xB992 : 0xB995) + unit) = 100;
}

/* --- icons 32 to 41: damage -------------------------------------------- */

/* The message is put together in the original's bank 2, in one of two places in turn, so that the same system twice
 * is a new message. */
static void damage_message(uint8_t system)
{
    uint8_t *to, *text;
    const uint8_t *from;
    uint16_t at = 0x995C;
    static uint8_t n, hundreds;

    orig_map(PAGE_ORIG_2);
    to = (uint8_t *)ORIG(0x995C);
    n = CONDITION(system);
    text = (uint8_t *)ORIG(0x9959);             /* the address of the last one */
    *text ^= 1;
    if (*text & 1) {
        ++to;
        ++at;
    }
    from = ORIG(*(const uint16_t *)ORIG(0x997B + 2 * system));
    while (*from)
        *to++ = *from++;
    from = ORIG(0x994C);                        /* what stands between the name and the number */
    memcpy(to, from, 8);
    to += 8;
    for (hundreds = '0'; n >= 100; n -= 100)
        ++hundreds;
    if (hundreds != '0')
        *to++ = hundreds;
    if (hundreds != '0' || n >= 10)
        *to++ = '0' + n / 10;
    *to++ = '0' + n % 10;
    from = ORIG(0x9957);                        /* the sign after it */
    to[0] = from[0];
    to[1] = 0;
    message(at);
}

static void damage_icon(uint8_t icon)
{
    lights_off(32, 10);
    light(icon, 1);
    icon -= 32;
    REPAIR_LIST = icon > 7;
    if (icon > 7)
        return;
    REPAIR_PAGE = (REPAIR_PAGE & ~1) | (icon == 7);
    DAMAGE_SYSTEM = icon;
    damage_message(icon);
}

/* --- icons 42 to 44: maps ---------------------------------------------- */

/* 3/256 of a place in the world. The value before it is halved is one of 16 bits. */
static int16_t map_value(const place_t *p)
{
    return (int16_t)((uint16_t)p->high * 6 + (((uint16_t)p->low * 6) >> 8)) >> 1;
}

static void map_find(void)
{
    uint8_t *map = AT(MAP_IN_USE), *island;
    int16_t x, y;
    thing_t *t;

    if (VIEW == 1 && RESOURCE_MAP) {
        island = AT(STOCKPILE_AT);
        /* A lost stockpile is island 0, so the enemy's island 0 is the only one that gives the message:
         * a fault of the original. */
        if (!STOCKPILE_ISLAND && island[2] & 2) {
            message(0xDF34);
            return;
        }
        x = (int8_t)island[0] * 128;
        y = (int8_t)island[1] * 128;
    } else {
        t = map_thing();
        if (!t)
            t = CARRIER;
        x = map_value(&t->x);
        y = map_value(&t->y);
        if (x == -1)
            x = 0;
        if (y == -1)
            y = 0;
    }
    map[0] = 6;
    *(int16_t *)(map + 1) = x;
    *(int16_t *)(map + 3) = y;
}

static void stockpile_choose(void)
{
    static uint8_t island;

    island = ISLAND_UNDER_CROSS;
    if (island == 0xFF)                         /* always so below zoom 5 */
        message(0xDF2B);
    else if (island == STOCKPILE_ISLAND)
        message(0xDF30);
    else if ((U8(ISLANDS_AT + 8 * island + 2) & 0x81) != 0x81)
        message(0xDF3C);
    else {
        U8(0xBB3B) = 8 * island;
        STOCKPILE_ISLAND = island;
        memset(AT(STOCKPILE), 0, ITEMS);        /* all that was on the island before is lost */
        message(0xDF44);
    }
}

static void map_program(void)
{
    uint8_t *to = destination();
    thing_t *t;

    if (!*to) {
        message(0xDF49);
        return;
    }
    memcpy(to - DESTINATIONS + 1, to + 1, 6);
    *(to - DESTINATIONS) = 2;
    t = map_thing();
    if (!t)
        return;                                 /* no message: a fault of the original */
    if (VIEW == 1 && DRONES_OUT)
        warning(0xBB28);
    autopilot_on(t);
    message(0xDF4D);
}

static void map_clear(void)
{
    uint8_t *to;
    thing_t *t;

    if (SUB_PAGE >= 3) {
        UNIT_INDEX = (WALRUS_VIEW ? LAUNCH_WALRUS : LAUNCH_MANTA) - 1;
        if (!unit_is_there())
            return;
        t = unit_thing();
        if (t->state != 4)
            return;
        t->state = 3;
        t->side &= ~0x40;
        *(destination() - DESTINATIONS) = 1;
        message(0xDE7E);
        return;
    }
    if (SUB_PAGE == 1 && RESOURCE_MAP == 1)
        return;                                 /* on the maps of the vehicles too: a fault of the original */
    to = destination();
    if (!*to)
        return;
    *to = 0;
    *(to - DESTINATIONS) = 1;
    t = map_thing();
    if (!t)
        return;
    t->side &= ~0x40;
    message(0xDF5A);
}

static void map_icon(uint8_t icon)
{
    UNIT_INDEX = (WALRUS_VIEW ? MAP_WALRUS : MAP_MANTA) - 1;
    if (icon == 42)
        map_find();
    else if (icon == 43)
        map_clear();
    else if (VIEW == 1 && RESOURCE_MAP)
        stockpile_choose();
    else
        map_program();
}

/* --- icons 46 to 51: drones -------------------------------------------- */

#define PATTERNS 0x9B6F                 /* bank 2: two places for each of four patterns */

static uint8_t below(int8_t v, uint8_t limit)
{
    return (uint8_t)(v < 0 ? -v : v) < limit;
}

static void drones_program(void)
{
    int8_t *place = (int8_t *)AT(0xB967);

    /* a place on the ship goes behind it */
    if (below(place[0], 20) && below(place[1], 36)) {
        place[0] = 0;
        place[1] = -44;
    }
    if (below(place[2], 14) && below(place[3], 31)) {
        place[2] = 0;
        place[3] = -38;
    }
    memcpy(AT(0xB979), place, 4);
    message(0xDF74);
}

static void drone_icon(uint8_t icon)
{
    uint8_t *state = AT(0xB971 + DRONE);        /* DRONE_STATE */

    switch (icon) {
    case 46:
    case 47:
        DRONE = icon - 45;
        light(icon, 1);
        light(icon ^ 1, 0);
        break;
    case 48:
        if (*state == 1)
            message(0xDF8E);
        else if (*state) {
            --*state;
            message(0xDF82);
        } else if (!DRONES_IN_STORES)
            message(0xE2BC);
        else if (carrier_fit()) {
            *state = 1;
            DRONE_LAUNCH = 1;
            --DRONES_IN_STORES;
            ++DRONES_OUT;
            U8(0xBB28 + DRONE) = 0;
            U16(0xB973 + 2 * DRONE) = 0xE000;   /* across 0, along -32 */
            message(0xDF9C);
        }
        break;
    case 49:
        if (!*state)
            message(0xDF64);
        else if (*state == 2)
            message(0xDF6D);
        else if (carrier_fit()) {
            *state = 2;
            message(0xDF6D);
        }
        break;
    case 50:
        drones_program();
        break;
    case 51:
        DRONE_PATTERN = (DRONE_PATTERN + 1) & 3;
        orig_map(PAGE_ORIG_2);
        memcpy(AT(0xB967), ORIG(PATTERNS + 4 * DRONE_PATTERN), 4);
    }
}

/* --- icons 52 and 53: launch and return -------------------------------- */

static int8_t sine(uint8_t angle)
{
    return (int8_t)*ORIG(0x6D00 + angle);
}

/* a * b / 128, rounded. */
static int16_t part_of(int8_t a, int8_t b)
{
    return (2 * a * b + 128) >> 8;
}

/* The cone behind the carrier. The differences are 8 bits and wrap, so a Walrus far away can be in it too: a fault of
 * the original. */
static uint8_t in_cone(const thing_t *t)
{
    static uint8_t angle;
    static int8_t across, along;
    int16_t forward;
    int8_t side;

    orig_map(PAGE_ORIG_5);
    angle = -(uint8_t)(CARRIER->heading >> 8);
    along = (int8_t)(uint8_t)(t->y.high - CARRIER->y.high) >> 1;
    across = (int8_t)(uint8_t)(t->x.high - CARRIER->x.high) >> 1;
    side = part_of(across, sine(angle + 64)) + part_of(along, sine(angle));
    forward = part_of(along, sine(angle + 64)) - part_of(across, sine(angle));
    forward = (int8_t)(forward + 2);
    if (forward >= 0)
        return 0;
    return (uint8_t)(side < 0 ? -side : side) < (uint8_t)(4 - forward);
}

static void launch_icon(uint8_t icon)
{
    thing_t *t;
    static uint8_t walrus, state;

    walrus = WALRUS_VIEW;
    LAUNCH_FOLLOW = 0;
    LAUNCH_ANGLE = walrus ? 0x80 : 0;
    UNIT_INDEX = (walrus ? LAUNCH_WALRUS : LAUNCH_MANTA) - 1;
    state = *unit_state();
    t = unit_thing();
    if (icon == 52) {
        if (state || t->state == 5) {
            message(0xDFD2);
            return;
        }
        if (!carrier_fit())
            return;
        /* a second click while the vehicle still rolls starts this again: a fault of the original */
        t->state = 1;
        LAUNCH_FOLLOW = 1;
        autopilot_on(t);
        FOLLOW_PASSES = 65;
        FOLLOWED_UNIT = UNIT_INDEX + (walrus ? 1 : 0x81);
        if (walrus) {
            t->timer = 20;
            DOCK_DOOR = 0x8F;
            t->b23 = 15;
            t->speed = CARRIER->speed > 7 ? -7 : -CARRIER->speed;
            message(0xDFAB);
        } else {
            t->timer = 30;
            t->speed = CARRIER->speed;
            t->b23 = CARRIER->speed + 40;
            message(0xDFBB);
        }
        return;
    }
    if (state & 1)
        message(0xDFD2);
    else if (state != 2 || !t->state)
        message(0xDFD6);
    else if (t->state < 3)
        message(0xDFC5);
    else if (t->state == 6)
        ;
    else if (t->state != 3)
        message(0xDFDF);
    else if (walrus && !in_cone(t))
        message(0xE1EB);
    else {
        t->state = 4;
        autopilot_on(t);
        message(0xDFC2);
    }
}

/* --- icons 61 to 65 ---------------------------------------------------- */

static void turret_weapon_icon(uint8_t icon)
{
    thing_t *t = (thing_t *)AT(LIVE);
    static uint8_t now, next;

    now = t->side >> 2 & 3;
    next = icon - 60;
    if (next == 1) {
        if (now == 1)
            return;
    } else if (now == 2 || !HAMMERHEADS)
        next = 0;
    t->side = (t->side & ~0x0C) | next << 2;
    light(61, next == 1);
    if (next)
        light(62, next == 2);
}

static void order_slider(uint8_t icon)
{
    static uint8_t v;

    if (icon == 63 && VIEW != 4)
        return;
    v = slider();
    if (v == 255)
        return;
    if (icon == 63)
        MANTA_HEIGHT_ORDER(MAP_MANTA) = (uint16_t)v << 6;
    else if (VIEW != 1 && VIEW != 3)
        MANTA_SPEED_ORDER(MAP_MANTA) = v << 2;
    else if (v < 8)
        message(0xE15D);
    else if (VIEW == 3)
        WALRUS_SPEED_ORDER(MAP_WALRUS) = v - 8;
    else
        CARRIER_SPEED_ORDER = 2 * (v - 8);
}

static void clock_icon(void)
{
    if (MESSAGE == 0xE2E1 && MESSAGE_TIME)
        SOUND_CLICK = 1;
    TIME_LAPSE = 25;
    message(0xE2E1);
}

/* --- the click --------------------------------------------------------- */

static uint8_t icon_click(uint8_t icon)
{
    LAST_ICON = icon;
    if ((CLICK_COLOUR & 0x3F) != CELL_NONE && icon != 18 && icon != 19)
        return 0;
    SOUND_CLICK = 18;
    if (icon < 4)
        unit_icon(icon);
    else if (icon < 7)
        weapon_icon(icon);
    else if (icon == 7) {
        light(7, 1);
        return 1;
    } else if (icon < 13)
        view_icon(icon);
    else if (icon < 18)
        sub_page_icon(icon);
    else if (icon < 20)
        steering_icon(icon);
    else if (icon < 23)
        size_icon(icon);
    else if (icon < 27)
        arrow_icon(icon);
    else if (icon == 27)
        speed_slider();
    else if (icon == 28)
        middle_icon();
    else if (icon < 32)
        fitting_icon(icon);
    else if (icon < 42)
        damage_icon(icon);
    else if (icon < 45)
        map_icon(icon);
    else if (icon < 52)
        drone_icon(icon);
    else if (icon < 54)
        launch_icon(icon);
    else if (icon < 56)
        map_kind_icon(icon);
    else if (icon < 61)
        stores_icon(icon);
    else if (icon < 63)
        turret_weapon_icon(icon);
    else if (icon < 65)
        order_slider(icon);
    else
        clock_icon();
    return 0;
}

void *panel_click(void)
{
    static uint8_t x, y, icon, pause;

    if (!pointer_shown || !(FIRE_STATE & 1) || CLICKS_OFF & 1)
        return 0;
    x = CLICK_X;
    y = CLICK_Y;
    pause = 0;
    icon = 0;
    if (y < 128) {
        icon = column_icon(x, y);
        if (icon)
            CLICK_COLOUR = CELL_NONE;
        else if (x >= 32 && x < 224 && y >= 16 && y < 112) {
            /* The original uses such a click up on the system pages. Here front_click takes it. */
            if (PAGE < 4)
                return 0;
            window_click();
        }
    } else {
        y = (y & 0xF8) << 2 | x >> 3;           /* the cell, from row 16 */
        CLICK_COLOUR = cell_colour(y);
        if (CLICK_COLOUR & 0x40) {
            list_map(CLICK_LIST);
            icon = cell_icon(y);
        }
    }
    if (icon)
        pause = icon_click(icon);
    ++panel_change;
    FIRE_STATE &= ~1;
    CONTROL_HIDES = 0;
    return (void *)(uintptr_t)pause;
}

static void pause_wait(void)
{
#ifndef HOST
    static uint16_t n;

    for (n = 2000; n; --n)
        intrinsic_nop();
#endif
}

/* The world stands still until the next press of the fire button. */
void panel_pause(void)
{
    interrupts_off();
    while (fire_down())
        ;
    pause_wait();
    while (!fire_down())
        ;
    pause_wait();
    while (fire_down())
        ;
    SOUND_STOPPED = 0;
    FIRE_STATE = 0;
    light(7, 0);
    interrupts_on();
}
