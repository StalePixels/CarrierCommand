/* The test program of the strategy. next.py writes the original's banks to RAM, then `passes`.
 * The program starts an action game and runs that many passes of the strategic part, as next_passes() of
 * host.c does on the computer. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "rules/strategy.h"

#include "next_passes.h"

volatile uint16_t passes;
volatile uint8_t ready;
uint8_t rnd_byte;

uint8_t rnd_more(void)
{
    return rnd_byte;
}

/* Calls into the view. */
uint8_t sight_found(void)
{
    return 0;
}

void eye_from_live(void)
{
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    passes = 0;
    ready = 1;
    for (;;) {
        while (!passes)
            ;
        next_start();
        while (passes) {
            next_pass();
            --passes;
        }
        ready = 2;
        while (!passes)
            ;
    }
}
