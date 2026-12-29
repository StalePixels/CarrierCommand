/* The machine under the panel for the tests: the state, the original's banks, the ports. Python drives it (common.py). */
#include <string.h>
#include "panel/panel.h"
#include "panel/ports.h"
#include "draw/draw.h"
#include "game/pages.h"
#include "rules/helpers.h"

uint8_t mem[65536];
#ifndef WITH_DRAW                          /* or src/draw/draw.c has them */
uint8_t host_banks[128][8192];          /* the pages of the original's memory: PAGE_ORIG_n */
const uint8_t *host_orig;
#endif
uint8_t rows[8], joystick, mouse_x, mouse_y, mouse_buttons;
uint8_t random_value;
int fires;

#ifndef WITH_DRAW
void orig_map(uint8_t page)
{
    host_orig = host_banks[page];
}
#endif

uint8_t port_in(uint16_t port)
{
    uint8_t v = 0xBF;

    if (port == KEMPSTON)
        return joystick;
    if (port == MOUSE_X)
        return mouse_x;
    if (port == MOUSE_Y)
        return mouse_y;
    if (port == MOUSE_BUTTONS)
        return mouse_buttons;
    for (int i = 0; i < 8; i++)
        if (!(port >> (8 + i) & 1))
            v &= rows[i];
    return v;
}

uint8_t rnd_more(void)
{
    return random_value;
}
void fire(void)
{
    fires++;
}
uint16_t free_at(void)
{
    return (uint8_t *)thing_free() - mem;
}
void setup_at(uint16_t t, uint8_t type, uint8_t value, uint8_t island, uint16_t by)
{
    thing_setup((thing_t *)(mem + t), type, value, island, (thing_t *)(mem + by));
}
void fuel_at(uint16_t level, int8_t change)
{
    fuel_move(mem + level, change);
}
int click(void)
{
    return panel_click() != 0;
}
