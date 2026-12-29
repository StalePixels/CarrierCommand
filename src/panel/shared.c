/* What every part calls: lights, messages, warnings, the score. In main memory. */
#include "panel/panel.h"
#include "panel/inside.h"
#include "draw/draw.h"
#include "game/pages.h"

uint8_t pointer_shown, message_new, readout_blank, page_new, panel_change, radar_new, radar_noise;
int16_t readout_x, readout_y;
uint16_t readout_heading;
uint8_t lights[9];

/* The three texts that hold the name of an island, and the age of each. */
static const uint16_t island_texts[3] = { 0xAE6A, 0xAE6C, 0xAEA0 };
static const uint16_t island_ages[3] = { 0xBB2B, 0xBB2C, 0xBB2F };

void light(uint8_t icon, uint8_t on) CALLEE
{
    uint8_t *place = lights + (icon >> 3), bit = 1 << (icon & 7);

    if (on)
        *place |= bit;
    else
        *place &= ~bit;
}

uint8_t is_lit(uint8_t icon) FASTCALL
{
    return lights[icon >> 3] >> (icon & 7) & 1;
}

void lights_off(uint8_t first, uint8_t count) CALLEE
{
    do {
        light(first++, 0);
    } while (--count);
}

void lights_steering(uint8_t side) FASTCALL
{
    light(18, side & 0x10);
    light(19, side & 0x20);
}

void message(uint16_t at) FASTCALL
{
    if (GAME_ENDS)
        return;
    if (at != MESSAGE) {
        MESSAGE = at;
        ++message_new;
    }
    MESSAGE_TIME = 20;
}

void message_last(uint16_t at) FASTCALL
{
    message(at);
    GAME_ENDS = 1;
    MESSAGE_TIME = 50;
}

static void five_digits(uint16_t v, uint8_t *to)
{
    static const uint16_t tens[4] = { 10000, 1000, 100, 10 };
    static uint8_t i, digit;

    for (i = 0; i != 4; ++i) {
        digit = '0';
        while (v >= tens[i]) {
            v -= tens[i];
            ++digit;
        }
        *to++ = digit;
    }
    *to = '0' + (uint8_t)v;
}

/* The score has 8 digits. The low four overwrite the first digit of theirs with the last one of the high four,
 * so a score of 100 million loses its first digit: a fault of the original. */
static void score_text(void)
{
    static uint8_t i, left;
    uint8_t *to = AT(SCORE_DIGITS), *from;

    five_digits(SCORE_LOW, to + 3);
    if (SCORE_HIGH_CHANGED & 1)
        five_digits(SCORE_HIGH, to + 9);
    SCORE_HIGH_CHANGED >>= 1;
    for (i = 0; i != 4; ++i)
        to[i] = to[i + 10];
    from = to;
    for (left = 7; left && *from == '0'; --left)
        ++from;
    for (left += 2; left; --left)
        *to++ = *from++;
}

void message_pass(void)
{
    ++panel_change;
    if (MESSAGE_TIME) {
        if (--MESSAGE_TIME)
            return;
    } else {
        static uint8_t changed;

        changed = SCORE_CHANGED & 1;
        SCORE_CHANGED >>= 1;
        if (!changed || GAME_ENDS)
            return;
        score_text();
        MESSAGE = 0;
    }
    message(SCORE_TEXT);
    MESSAGE_TIME = 0;
}

uint8_t warning(uint16_t at) FASTCALL
{
    if (U8(at) & 127)
        return 0;
    U8(at) = 120;
    SOUND_ALARM = 64;
    return 1;
}

void warning_island(uint8_t island, uint16_t at, uint16_t text_at) CALLEE
{
    static uint8_t i;

    island += 0xE0;
    orig_map(PAGE_ORIG_2);
    for (i = 0; i != 3; ++i)
        if (*ORIG(island_texts[i]) == island)
            U8(island_ages[i]) = 0;
    U8(at) = 120;
    *(uint8_t *)ORIG(text_at) = island;
    SOUND_ALARM = 64;
}

void score_add(uint16_t points) FASTCALL
{
    SCORE_CHANGED = 1;
    points += SCORE_LOW;
    if (points >= 10000) {
        points -= 10000;
        SCORE_HIGH_CHANGED = 1;
        ++SCORE_HIGH;
    }
    SCORE_LOW = points;
}

void score_add_island(uint16_t points) FASTCALL
{
    if (!(U8(NEAR_ISLAND_AT + 2) & 1))
        score_add(points);
}

void autopilot_on(thing_t *vehicle) FASTCALL
{
    uint8_t page = 5;

    vehicle->side = (vehicle->side & ~0x10) | 0x60;
    if (vehicle->type == 12)
        page = 15;
    else if (vehicle->type == 10)
        page = 20;
    if (PAGE == page)
        pointer_shown = 1;
}

/* --- the lists of a page, for both banks of the panel ------------------- */

/* The icon of a cell of the bottom part, from the page's list: a count, then for each icon its number, its count of
 * cells, and the cells. */
uint8_t cell_icon(uint8_t cell) FASTCALL
{
    const uint8_t *p = ORIG(CLICK_LIST);
    static uint8_t left, icon, cells;

    for (left = *p++; left; --left) {
        icon = *p++;
        for (cells = *p++; cells; --cells)
            if (*p++ == cell)
                return icon;
    }
    return 0;
}

/* The list of the instrument boxes of a page, or 0. */
uint16_t instruments(void)
{
    if (PAGE < 5 || SUB_PAGE > 1)
        return 0;
    orig_map(PAGE_ORIG_2);
    return *(const uint16_t *)ORIG(0x9410 + 2 * (4 * SUB_PAGE + VIEW - 1));
}

/* The list of the icons of a page. The bank that has it is mapped. */
uint16_t icon_boxes(void)
{
    uint16_t at;

    orig_map(PAGE_ORIG_2);
    at = *(const uint16_t *)ORIG(0x920F + 2 * (PAGE - 5));
    list_map(at);
    return at;
}

void list_map(uint16_t at) FASTCALL
{
    orig_map(at < 0x8000 ? PAGE_ORIG_5 : PAGE_ORIG_2);
}
