/* The radar: the original's marks at their places on a round screen of our own. */
#include <string.h>
#include "panel/panel.h"
#include "panel/pictures.h"
#include "draw/draw.h"
#include "game/pages.h"

#define LEFT 24
#define TOP 136
#define SIZE 40
#define MIDDLE 20
#define ISLAND_LINE 218
#define NOISE 215

#ifdef HOST
#define ROW_AT(x, y) (host_picture[picture + 2 * ((y) >> 6)] + (((y) & 63) << 8 | (x)))
#else
#define ROW_AT(x, y) ((uint8_t *)(((uint16_t)((y) & 63) << 8) | (x)))
#endif

extern uint8_t radar_bin[];

/* The first pixel of the glass in each row, for the upper half: the lower half is the same upside down. */
static const uint8_t edges[MIDDLE] = { 20, 13, 11, 9, 8, 7, 6, 5, 4, 4, 3, 3, 2, 2, 2, 1, 1, 1, 1, 1 };

/* The colour of a mark, by the type of the thing. 0: none. */
static const uint8_t colours[21] = { 0, 10, 208, 14, 0, 0, 0, 0, 0, 13, 15, 10, 15, 217, 13, 218, 10, 217, 217, 217, 10 };

static void mark(uint8_t x, uint8_t y, uint8_t colour)
{
    static uint8_t edge;

    if (x >= SIZE || y >= SIZE)
        return;
    edge = edges[y < MIDDLE ? y : SIZE - 1 - y];
    if (x < edge || x >= SIZE - edge)
        return;
    *ROW_AT(LEFT + x, TOP + y) = colour;
}

static void line(int8_t x, int8_t y, int8_t to_x, int8_t to_y)
{
    static int16_t dx, dy, rest;
    static int8_t step_x, step_y;

    dx = to_x - x;
    dy = to_y - y;
    step_x = step_y = 1;
    if (dx < 0) {
        dx = -dx;
        step_x = -1;
    }
    if (dy < 0) {
        dy = -dy;
        step_y = -1;
    }
    rest = dx - dy;
    for (;;) {
        mark(x, y, ISLAND_LINE);
        if (x == to_x && y == to_y)
            return;
        if (2 * rest > -dy) {
            rest -= dy;
            x += step_x;
        } else {
            rest += dx;
            y += step_y;
        }
    }
}

/* 1016 is 1. Between two entries of the original's table: at the far side of the glass a step of it is a pixel. */
static int16_t sine(uint16_t angle)
{
    uint8_t i = angle >> 8;
    int8_t v = (int8_t)ORIG(0x6D00)[i];

    return v * 8 + (int8_t)((int8_t)ORIG(0x6D00)[(uint8_t)(i + 1)] - v) * (uint8_t)((uint8_t)angle >> 5);
}

/* a - b in steps of 8 units of the world, or 0x7FFF when it is too far for the radar. */
static int16_t apart(const place_t *a, const place_t *b)
{
    int16_t high = a->high - b->high;

    if (high < -500 || high > 500)
        return 0x7FFF;
    return (high << 5) + (a->low >> 3) - (b->low >> 3);
}

/* 0 to 39, or outside, for a place of half units. */
static int8_t pixel(int16_t v)
{
    v >>= RADAR_RANGE & 1 ? 7 : 8;
    if (v < -64)
        return -64;
    return v > 64 ? 64 : v;
}

/* The ground of the island: a square with its middle at the island and half a diagonal of 3968 units. */
static void island_put(void)
{
    const thing_t *t = THING(0);
    static uint8_t i;
    static int8_t xs[4], ys[4];
    static uint16_t angle;
    static int16_t s, c, dx, dy, x, y, across, along;

    if ((t->flags & 0x45) != 0x45)
        return;
    dx = apart(&t->x, &EYE->x);
    dy = apart(&t->y, &EYE->y);
    if (dx == 0x7FFF || dy == 0x7FFF)
        return;
    orig_map(PAGE_ORIG_5);
    angle = EYE->heading;
    s = sine(angle);
    c = sine(angle + 0x4000);
    x = (int16_t)(((int32_t)dx * c - (int32_t)dy * s) >> 8);
    y = (int16_t)(((int32_t)dx * s + (int32_t)dy * c) >> 8);
    along = 31 * sine(angle + 0x2000) >> 4;
    across = 31 * sine(angle + 0x6000) >> 4;
    xs[0] = MIDDLE + pixel(x + across);
    ys[0] = MIDDLE - pixel(y + along);
    xs[1] = MIDDLE + pixel(x + along);
    ys[1] = MIDDLE - pixel(y - across);
    xs[2] = MIDDLE + pixel(x - across);
    ys[2] = MIDDLE - pixel(y - along);
    xs[3] = MIDDLE + pixel(x - along);
    ys[3] = MIDDLE - pixel(y + across);
    for (i = 0; i != 4; ++i)
        line(xs[i], ys[i], xs[(i + 1) & 3], ys[(i + 1) & 3]);
}

/* A thing that the view placed in this pass: near enough for its picture, or on the island. */
static void things_put(void)
{
    const thing_t *t = THING(0);
    static uint8_t left, island, type, flags, colour;
    int8_t x, y;

    island = (t->flags & 0x45) == 0x45;
    for (left = THINGS; left; --left, ++t) {
        flags = t->flags;
        type = t->type;
        if ((flags & 3) != 1 || type > 20)
            continue;
        colour = colours[type];
        if (!colour)
            continue;
        if (type == 1 && !(t->side & 1)) {
            mark(MIDDLE, MIDDLE, 15);
            continue;
        }
        if (type < 4 && type != 1 ? !island : (flags & 0x44) != 0x44)
            continue;
        x = (int8_t)(uint8_t)((uint16_t)t->seen_x >> 8);
        y = (int8_t)(uint8_t)((uint16_t)t->seen_z >> 8);
        if (!(RADAR_RANGE & 1)) {
            x >>= 1;
            y >>= 1;
        }
        mark(MIDDLE + x, MIDDLE - y, colour);
    }
}

/* With a damaged radar: bytes of the original's bank 0, as in the original. */
static void noise_put(void)
{
    const uint8_t *from;
    static uint8_t x, y, byte;

    orig_map(PAGE_ORIG_0);
    from = ORIG(0xC000 + ((uint16_t)(radar_noise & 3) << 8) + radar_noise);
    for (y = 0; y != SIZE; ++y)
        for (x = 0; x != SIZE; ++x) {
            if (!(x & 7))
                byte = *from++;
            if (byte & 0x80)
                mark(x, y, NOISE);
            byte <<= 1;
        }
}

void radar_put(void)
{
    static uint8_t y;
    const uint8_t *from = radar_bin;

    third_map(2);
    for (y = TOP; y != TOP + SIZE; ++y, from += SIZE)
        memcpy(ROW_AT(LEFT, y), from, SIZE);
    if (RADAR_CONDITION < 50) {
        noise_put();
        return;
    }
    island_put();
    things_put();
}
