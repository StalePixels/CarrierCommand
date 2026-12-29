/* Clicks in the window: maps, repair rates, drones, stores, fitting. */
#include <string.h>
#include "panel/panel.h"
#include "panel/inside.h"
#include "draw/draw.h"
#include "game/pages.h"
#include "rules/helpers.h"

#define CLICK_SOUND (SOUND_CLICK = 18)

/* A place on the map, in half steps of 1/256 island step, to a place in the world: v * 128 / 3. */
static void place_store(uint8_t *to, int16_t v)
{
    static uint8_t minus, low;
    uint16_t size, third;
    int16_t high;

    minus = v < 0;
    size = minus ? -v : v;
    third = size / 3;
    size -= third * 3;
    low = (third & 1 ? 128 : 0) + (size ? size == 1 ? 42 : 85 : 0);
    high = third >> 1;
    if (minus) {
        low = -low;
        high = low ? ~high : -high;
    }
    to[0] = low;
    to[1] = (uint8_t)high;
    to[2] = (uint16_t)high >> 8;
}

static void map_click(void)
{
    uint8_t *to;
    static uint8_t shift;
    int16_t x, y;

    if (VIEW != 1) {
        UNIT_INDEX = (VIEW == 3 ? MAP_WALRUS : MAP_MANTA) - 1;
        if (!unit_is_there())
            return;
    }
    CLICK_SOUND;
    shift = 8 - (MAP_ZOOM & 7);
    x = (MAP_X + CLICK_X - 128) << shift;
    y = (MAP_Y + 64 - CLICK_Y) << shift;
    to = destination();
    to[0] = 1;
    place_store(to + 1, x);
    place_store(to + 4, y);
}

/* Not only on the page of the repair rates, but on each page of the carrier after it: a fault of the original. */
static void repair_click(void)
{
    static uint8_t row, x;

    if (REPAIR_LIST != 1)
        return;
    row = CLICK_Y - 40;
    x = CLICK_X - 144;
    if (row >= 64 || x >= 64)
        return;
    row >>= 3;
    if (x < 16)
        x = 2;
    else if (x >= 24 && x < 40)
        x = 1;
    else if (x >= 48)
        x = 0;
    else
        return;
    REPAIR_PRIORITY(row) = x;
    CLICK_SOUND;
}

static uint8_t near4(uint8_t a, uint8_t b)
{
    a -= b;
    return a < 4 || a > 252;
}

static void drone_click(void)
{
    uint8_t *place = AT(0xB967);
    static uint8_t across, along, other;

    CLICK_SOUND;
    across = 64 - CLICK_Y;
    along = CLICK_X - 128;
    other = DRONE == 1 ? 2 : 0;
    if (near4(place[other], across) && near4(place[other + 1], along)) {
        message(0xE2F3);
        return;
    }
    place += 2 - other;
    place[0] = across;
    place[1] = along;
}

/* Is there a bay for one more vehicle of a kind? */
static uint8_t bay_free(uint8_t item)
{
    const uint8_t *state = AT(item == 14 ? MANTA_STATES : WALRUS_STATES);
    uint8_t count = item == 14 ? MANTA_SPARES : WALRUS_SPARES;
    static uint8_t left;

    for (left = 3; left; --left)
        if (*state++ != 3)
            ++count;
    return count < 6;
}

/* One unit from the stockpile to the ship. */
static void transfer(uint8_t item)
{
    const uint16_t *stocks;             /* the address of each stock on board */
    uint8_t *from = AT(STOCKPILE + item), *to;
    static uint8_t i, sum;

    if (NEAR_ISLAND != STOCKPILE_ISLAND) {
        message(0xE07E);
        return;
    }
    if (ISLAND_DISTANCE >= 16) {
        message(0xE088);
        return;
    }
    orig_map(PAGE_ORIG_2);
    stocks = (const uint16_t *)ORIG(0xAA0A);
    sum = 0;
    for (i = 0; i != ITEMS; ++i)
        sum += U8(stocks[i]);
    to = AT(stocks[item]);
    if (sum >= 251)
        message(0xE1FC);
    else if ((item == 14 || item == 15) && !bay_free(item))
        message(0xE2C7);
    else if (!*from)
        message(0xE05A);
    else if (*to >= 99)
        message(0xE064);
    else {
        ++*to;
        --*from;
    }
}

static void stores_click(void)
{
    uint8_t *amount;
    static uint8_t x, item;

    if (STORES_LIST < 2)
        return;
    x = CLICK_X - 40;
    item = 0;
    if (x >= 24) {
        x -= 96;
        if (x >= 24)
            return;
        item = 10;
    }
    if ((uint8_t)(CLICK_Y - 25) >= 80)
        return;
    item += (uint8_t)(CLICK_Y - 25) >> 3;
    if (item == ITEMS) {                        /* the two arrows */
        if (STORES_LIST != 3)
            return;
        CLICK_SOUND;
        amount = AT(PRODUCTION + PRODUCTION_ITEM);
        if (x < 12) {
            if (*amount < 99)
                ++*amount;
        } else if (*amount)
            --*amount;
        return;
    }
    CLICK_SOUND;
    if (STORES_LIST == 2)
        U8(PRIORITY + item) = 2 - (x >> 3);
    else if (STORES_LIST == 3)
        PRODUCTION_ITEM = item;
    else
        transfer(item);
}

static void fuel_click(void)
{
    uint8_t *level;
    static uint8_t want;

    want = 65 - CLICK_Y;
    if (want == 33)
        return;
    CLICK_SOUND;
    level = VIEW == 3 ? AT(0xB8D1 + FIT_WALRUS) : AT(0xB8D4 + FIT_MANTA);
    want -= *level;
    if (want)
        fuel_move(level, want);
}

static void weight_message(uint8_t weight)
{
    static uint8_t tail[4], digits[3], i;
    uint8_t *to;

    orig_map(PAGE_ORIG_0);
    memcpy(tail, ORIG(0xF04F), 4);              /* the last 0 and the unit */
    orig_map(PAGE_ORIG_2);
    digits[0] = weight / 100;
    weight %= 100;
    digits[1] = weight / 10;
    digits[2] = weight % 10;
    i = digits[0] ? 0 : digits[1] ? 1 : 2;
    to = (uint8_t *)ORIG(0xAD82);
    for (; i != 3; ++i)
        *to++ = '0' + digits[i];
    memcpy(to, tail, 4);
    U8(0xB911) = 0x30;                          /* another address, as the number is new at the same one */
    message(0xAD75);
}

static void load_click(uint8_t pad)
{
    uint8_t *places = AT(WEAPON_PLACES), *stock;
    static uint8_t item, walrus, limit;

    walrus = VIEW != 4;
    if (walrus && !pad)
        return;
    CLICK_SOUND;
    if (places[pad] != 0xFF) {
        message(0xDEA9);
        return;
    }
    if (walrus) {
        item = FIT_WALRUS_ITEM;
        if ((uint8_t)(item - 1) < 4) {
            if (pad != 1) {
                message(0xDED4);
                return;
            }
        } else if (pad != 2) {
            message(0xDECC);
            return;
        }
        stock = AT(WEAPON_STOCK + 2 * item);
        limit = 201;
    } else {
        item = FIT_MANTA_ITEM;
        if (item < 2 && pad) {
            message(0xDEDB);
            return;
        }
        stock = AT(WEAPON_STOCK + 16 + 2 * item);
        limit = 76;
    }
    if (!stock[0]) {
        message(0xDEB3);
        return;
    }
    if ((uint8_t)(places[3] + stock[1]) >= limit) {
        message(0xDEBA);
        return;
    }
    places[3] += stock[1];
    --stock[0];
    places[pad] = item;
    weight_message(places[3]);
}

/* On the page of the view and of the launch too: a fault of the original. */
static void fitting_click(void)
{
    uint8_t *item;
    static uint8_t x, y, last;

    x = CLICK_X;
    y = CLICK_Y;
    if (y < 32)
        return;
    if (y < 66 && x >= 152 && x < 160) {
        fuel_click();
        return;
    }
    if (y < 48 && x < 104) {
        if (x >= 88) {
            weapons_unload(0, 0);
            CLICK_SOUND;
            return;
        }
        item = VIEW == 4 ? &FIT_MANTA_ITEM : &FIT_WALRUS_ITEM;
        last = VIEW == 4 ? 3 : 7;
        if (x >= 40 && x < 56)
            *item = (*item + 1) & last;
        else if (x >= 64 && x < 80)
            *item = (*item - 1) & last;
        else
            return;
        CLICK_SOUND;
        return;
    }
    if (x >= 160 && x < 176) {
        if (y >= 80 && y < 96)
            load_click(1);
    } else if (x >= 176 && x < 192) {
        if (y >= 56 && y < 72)
            load_click(0);
    } else if (x >= 192 && x < 208) {
        if (y >= 80 && y < 96)
            load_click(2);
    }
}

void window_click(void)
{
    if (!VIEW)
        return;
    if (VIEW == 2) {
        if (SUB_PAGE == 1)
            drone_click();
    } else if (SUB_PAGE == 1)
        map_click();
    else if (VIEW != 1) {
        if (SUB_PAGE != 4)
            fitting_click();
    } else if (SUB_PAGE == 3)
        stores_click();
    else
        repair_click();
}
