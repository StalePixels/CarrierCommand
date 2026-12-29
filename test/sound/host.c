/* The ports of the AY chips for the sound's own code on the host. */
#include <string.h>
#include "game/state.h"
#include "game/rnd.h"

__attribute__((aligned(16))) uint8_t mem[65536], bank_4[16384];
uint8_t chips[3][16];                   /* what is in the chips */
uint32_t shapes[3];                     /* how often the shape was written */
uint8_t mode = 0x20, more, bad;         /* NextReg 0x08, the R register, a write that is wrong */
uint32_t writes;
static uint8_t chip, number;

void port_select(uint8_t value)
{
    if ((value & 0xFC) != 0xFC || value == 0xFC)
        bad = 1;
    chip = 0xFF - value;
}
void port_register(uint8_t n, uint8_t value)
{
    if (!(mode & 2) || mode & 0x20 || n > 13)
        bad = 1;
    ++writes;
    number = n;
    chips[chip][n] = value;
    if (n == 13)
        ++shapes[chip];
}
uint8_t port_mode(void) { return mode; }
void port_mode_set(uint8_t value) { mode = value; }
uint8_t selected(void) { return chip; }
uint8_t irq_off(void) { return 1; }
void irq_back(uint8_t state) { (void)state; }
uint8_t rnd_more(void) { return more; }
