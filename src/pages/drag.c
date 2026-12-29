/* A click with CONTROL on a chart: that place, or the island nearest to it, comes to the middle, one zoom nearer. */
#include "game/names.h"
#include "game/pass.h"

static uint16_t size(int16_t v)
{
    return v < 0 ? -(uint16_t)v : v;
}

/* v / 128, rounded down, but -64 to -1 give 0. */
static int8_t to_island(int16_t v)
{
    v >>= 6;
    return v == -1 ? 0 : v >> 1;
}

static uint16_t square(uint8_t a, uint8_t b)
{
    int8_t d = a - b;
    uint8_t n = d < 0 ? -d : d;

    return (uint16_t)n * n;
}

/* The last of the nearest ones. */
static const uint8_t *nearest(uint8_t x, uint8_t y)
{
    const uint8_t *island = AT(ISLANDS_AT), *found = island + 31 * 8;
    uint16_t best = 30000, d;
    uint8_t n;

    for (n = 32; n; --n, island += 8) {
        d = square(island[0], x) + square(island[1], y);
        if (d <= best) {
            best = d;
            found = island;
        }
    }
    return found;
}

void *map_drag(void)
{
    uint8_t *map, back;
    const uint8_t *island;
    int16_t x, y;

    if (!(CONTROL_STATE & 2))
        return 0;
    CONTROL_STATE &= ~2;
    if (VIEW == 2)
        return 0;
    map = AT(MAP_IN_USE);
    back = ~map[0] & 7;
    x = (int16_t)(((uint16_t)DRAG_X - 128) << back) + (int16_t)(map[1] | (uint16_t)map[2] << 8);
    y = (int16_t)((64 - (uint16_t)DRAG_Y) << back) + (int16_t)(map[3] | (uint16_t)map[4] << 8);
    if (size(y) > 0x1800 || size(x) > 0x3000)
        return 0;
    if (map[0] != 7) {
        island = nearest(to_island(x), to_island(y));
        ENEMY_NEAREST_AT = ISLANDS_AT + (uint16_t)(island - AT(ISLANDS_AT));
        x = (int8_t)island[0] * 128;
        y = (int8_t)island[1] * 128;
    }
    map[1] = x;
    map[2] = (uint16_t)x >> 8;
    map[3] = y;
    map[4] = (uint16_t)y >> 8;
    POINTER_X = 0x80;
    POINTER_Y = 0x40;
    if (map[0] != 7)
        ++map[0];
    return 0;
}
