/* Fire, CONTROL, the keyboard, and the pointer: what the interrupt does. */
#include "panel/panel.h"
#include "panel/ports.h"
#include "panel/sprite.h"

uint8_t warning_wait = 1;               /* ticks until the ages of the warnings fall */

/* Each row from its outer key: SPACE, SYMBOL SHIFT, M ... to CAPS SHIFT, Z, X, C, V. The order of the rows is that in
 * which the first key counts. 0 SYMBOL SHIFT, 1 CAPS SHIFT, 2 SPACE, 3 ENTER. */
static const uint8_t key_codes[40] = {     /* the last key first */
    'V', 'C', 'X', 'Z', 1, 'G', 'F', 'D', 'S', 'A', 'T', 'R', 'E', 'W', 'Q', '5', '4', '3', '2', '1',
    '6', '7', '8', '9', '0', 'Y', 'U', 'I', 'O', 'P', 'H', 'J', 'K', 'L', 3, 'B', 'N', 'M', 0, 2
};

uint8_t key_down(uint16_t pair) FASTCALL
{
    return !(ROW(U8(pair)) & U8(pair + 1));
}

uint8_t fire_down(void)
{
    switch (DEVICE) {
    case 0:
        return !(ROW(0xEF) & 1);
    case 2:
        return !(port_in(MOUSE_BUTTONS) & 2);
    case 3:
        return port_in(KEMPSTON) & 16;
    }
    return key_down(KEY_FIRE);
}

static uint8_t control_down(void)
{
    if (CLICKS_OFF & 1)
        return 0;
    if (DEVICE == 2)
        return !(port_in(MOUSE_BUTTONS) & 1);
    return key_down(KEY_CONTROL);
}

/* A click at the first tick, at the 30th, then every 5. */
static void fire_tick(void)
{
    if (!fire_down()) {
        FIRE_STATE &= ~6;
        FIRE_TICKS = 0;
        return;
    }
    ++FIRE_TICKS;
    if (FIRE_STATE & 4) {
        if (FIRE_TICKS != 5)
            return;
        FIRE_TICKS = 0;
    } else if (FIRE_TICKS == 30) {
        FIRE_STATE |= 4;
        FIRE_TICKS = 0;
    } else if (FIRE_TICKS != 1)
        return;
    FIRE_STATE |= 1;
    CLICK_X = POINTER_X;
    CLICK_Y = POINTER_Y;
}

static uint8_t key_find(void)
{
    static uint8_t row, mask, keys;
    const uint8_t *code = key_codes + 39;

    for (row = 0x7F; ; row = row >> 1 | 0x80) {
        keys = ROW(row);
        for (mask = 1; mask != 32; mask <<= 1, --code)
            if (!(keys & mask)) {
                LAST_KEY = *code;
                KEY_STATE |= 2;
                LAST_KEY_MASK = mask;
                LAST_KEY_ROW = row;
                if (*code == '0' && !(ROW(0xFE) & 1))
                    LAST_KEY = 4;
                return 1;
            }
        if (row == 0xFE)
            break;
    }
    KEY_STATE &= ~2;
    return 0;
}

/* The name of a saved game. */
static void name_type(uint8_t key)
{
    uint8_t cursor;

    KEY_STATE = 0;
    if (key < 2)
        return;
    if (key == 3) {
        NAME_STEP = 1;
        return;
    }
    cursor = U8(0xB9E1);
    if (key == 4) {
        if (!NAME_LENGTH)
            return;
        --NAME_LENGTH;
        --cursor;
    } else {
        if (NAME_LENGTH & 8)
            return;
        ++NAME_LENGTH;
        U8(NAME_CURSOR) = key == 2 ? ' ' : key;
        ++cursor;
    }
    U8(0xB9E1) = cursor;
}

static void keyboard_tick(void)
{
    if (!key_find()) {
        if (!(KEY_STATE & 1))
            REPEAT_KEY = 0;
        return;
    }
    if (LAST_KEY != REPEAT_KEY) {
        REPEAT_KEY = LAST_KEY;
        REPEAT_WAIT = 25;
    } else {
        if (--REPEAT_WAIT)
            return;
        REPEAT_WAIT = 15;
    }
    KEY_STATE |= 1;
    /* CAPS SHIFT with 5 to 8 is a cursor key on the page that loads a game: front_page takes it. The original types
     * the digit. */
    if (PAGE == 1 && LAST_KEY >= '5' && LAST_KEY <= '8' && !(ROW(0xFE) & 1))
        return;
    if (PAGE < 2 && !NAME_STEP)
        name_type(LAST_KEY);
}

static void control_tick(void)
{
    if (FIRE_STATE & 1)
        return;
    if (!CONTROL_HIDES && PAGE != 10) {
        if (SUB_PAGE == 1 && control_down() && POINTER_X >= 32 && POINTER_X < 224 && POINTER_Y >= 16 && POINTER_Y < 112) {
            DRAG_X = POINTER_X;
            DRAG_Y = POINTER_Y;
            CONTROL_STATE |= 2;
        }
        return;
    }
    if (!control_down()) {
        CONTROL_STATE &= ~1;
        return;
    }
    if (CONTROL_STATE & 1 || !VEHICLE_LIVE)
        return;
    if (PAGE != 10 && ((thing_t *)AT(LIVE))->side & 0x20)
        return;
    CONTROL_STATE |= 1;
    pointer_shown ^= 1;
}

/* One axis: `now` has the direction bits of the axis, `more` the one that makes the speed positive. */
static uint8_t axis(uint8_t now, uint8_t more, uint8_t both, int8_t *speed, uint8_t *wait)
{
    if (!now || now == both) {
        *speed = 0;
        *wait = 4;
        return 0;
    }
    if (now != (STICK_LAST & both)) {
        *speed = now & more ? 1 : -1;
        *wait = 4;
    } else if (!--*wait) {
        *wait = 4;
        if (now & more) {
            if (*speed < 8)
                ++*speed;
        } else if (*speed > -8)
            --*speed;
    }
    return now;
}

/* Bits: 4 left, 3 right, 2 down, 1 up, 0 fire. */
static uint8_t directions(void)
{
    static uint8_t bits, i;
    uint8_t raw;

    switch (DEVICE) {
    case 0:
        return ~ROW(0xEF) & 31;
    case 1:
        raw = ~ROW(0xEF);
        bits = raw & 4 ? 8 : 0;                 /* 8 */
        if (raw & 16)                           /* 6 */
            bits |= 4;
        if (raw & 8)                            /* 7 */
            bits |= 2;
        if (!(ROW(0xF7) & 16))                  /* 5 */
            bits |= 16;
        if (!(ROW(0x7F) & 1))
            bits |= 1;
        return bits;
    case 3:
        raw = port_in(KEMPSTON);
        bits = raw & 4;
        if (raw & 1)
            bits |= 8;
        if (raw & 2)
            bits |= 16;
        if (raw & 8)
            bits |= 2;
        if (raw & 16)
            bits |= 1;
        return bits;
    }
    bits = 0;
    for (i = 0; i != 10; i += 2)
        bits = bits << 1 | key_down(KEY_PAIR + i);
    return bits;
}

static void stick_tick(void)
{
    static uint8_t now, x, y;

    if (DEVICE == 2) {
        x = port_in(MOUSE_X) << 1;
        y = ~port_in(MOUSE_Y);
        STICK_X = x - MOUSE_LAST_X;
        STICK_Y = y - MOUSE_LAST_Y;
        MOUSE_LAST_X = x;
        MOUSE_LAST_Y = y;
        return;
    }
    now = directions();
    y = axis(now & 6, 4, 6, &STICK_Y, &STICK_Y_WAIT);
    x = axis(now & 24, 8, 24, &STICK_X, &STICK_X_WAIT);
    STICK_LAST = (now & 1) | x | y;
}

static uint8_t moved(uint8_t place, int8_t speed, uint8_t last)
{
    int16_t to = (int16_t)place + speed;

    if (to < 8)
        return 8;
    return to > last ? last : (uint8_t)to;
}

void panel_tick(void)
{
    uint8_t *age;
    static uint8_t left;

    ++TICKS_IN_PASS;
    ++TICKS;
    fire_tick();
    keyboard_tick();
    control_tick();
    stick_tick();
    if (pointer_shown && !CLICKS_OFF) {
        POINTER_X = moved(POINTER_X, STICK_X, 247);
        POINTER_Y = moved(POINTER_Y, STICK_Y, 175);
    }
    pointer_put();
    if (--warning_wait)
        return;
    warning_wait = 49;
    age = AT(WARNINGS);
    for (left = 32; left; --left, ++age)
        if (*age & 127)
            --*age;
}

void panel_reset(void)
{
    POINTER_X = 124;
    POINTER_Y = 8;
    pointer_shown = 1;
    FIRE_STATE = 0;
}

/* Faster, slower, stop; then the keys of the units, which make a click on the icon of the unit. */
void panel_keys(void)
{
    thing_t *vehicle = (thing_t *)AT(LIVE);
    static uint8_t keys;
    static int8_t step, highest, lowest;
    int16_t speed;

    if (FIRE_STATE & 1)
        return;
    if (VEHICLE_LIVE && !(vehicle->side & 0x20)) {
        if (vehicle->type == 12) {
            step = 1;
            highest = 24;
            lowest = -7;
        } else if (vehicle->type == 1) {
            step = 2;
            highest = 48;
            lowest = -14;
        } else {
            step = 4;
            highest = 127;
            lowest = 0;
        }
        if (key_down(KEY_FASTER))
            keys = 1;
        else if (key_down(KEY_SLOWER)) {
            keys = 1;
            step = -step;
        } else {
            keys = 0;
            if (key_down(KEY_STOP))
                vehicle->b23 = 0;
        }
        if (keys) {
            speed = (int8_t)(vehicle->b23 + step);
            if (speed >= 0) {
                if (speed >= highest)
                    return;             /* at the end of the range the unit keys are not read: a fault of the original */
                vehicle->b23 = speed;
            } else {
                if (!lowest)
                    return;
                if (speed >= lowest)
                    vehicle->b23 = speed;
            }
            if (vehicle->type == 12)
                return;                 /* with a speed key down, a Walrus does not read the unit keys: a fault too */
        }
    }
    if (PAGE != 11 && PAGE < 15)
        return;
    keys = ROW(0xF7);
    if (!(keys & 1))
        keys = 32;
    else if (!(keys & 2))
        keys = 56;
    else if (keys & 4 || PAGE == 11)
        return;
    else
        keys = 80;
    CLICK_X = keys;
    CLICK_Y = 144;
    FIRE_STATE |= 1;
}
