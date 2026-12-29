/* What the rules need from outside, for the tests on the host. */
#include "game/state.h"
#include "game/rnd.h"
#include "rules/objects.h"
#include "rules/strategy.h"

uint8_t mem[65536];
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

#include "next_passes.h"

void host_passes(uint16_t passes)
{
    for (next_start(); passes; --passes)
        next_pass();
}
