/* What the whole game needs from the machine, for the test on the host. */
#include <string.h>
#include "game/state.h"

uint8_t mem[65536];
uint8_t rnd_byte;
uint16_t two_found[2];
uint8_t rows[8], joystick;
uint8_t bank_4[16384];

uint8_t rnd_more(void)
{
    return rnd_byte;
}

uint8_t port_in(uint16_t port)
{
    uint8_t v = 0xBF;

    if (port & 1)
        return (port & 0xE0) ? 0xFF : joystick;
    for (int i = 0; i < 8; i++)
        if (!(port >> (8 + i) & 1))
            v &= rows[i];
    return v;
}

void layer2_off(void) { }
void *front_page(void) { return 0; }

/* The chips are not compared here. */
void port_select(uint8_t value) { (void)value; }
void port_register(uint8_t n, uint8_t value) { (void)n; (void)value; }
uint8_t port_mode(void) { return 0x20; }
void port_mode_set(uint8_t value) { (void)value; }
uint8_t selected(void) { return 0; }
uint8_t irq_off(void) { return 1; }
void irq_back(uint8_t state) { (void)state; }
uint8_t radar_bin[1];
