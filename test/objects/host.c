/* What the things need from outside, for the tests on the host. */
#include "game/rnd.h"
#include "rules/objects.h"

uint8_t mem[65536];
uint8_t rnd_byte;
uint16_t two_found[2];                  /* strategy_main.c has it on the Next */
uint8_t in_sight;                       /* the answer of sight_found() */

uint8_t rnd_more(void)
{
    return rnd_byte;
}

uint8_t sight_found(void)
{
    return in_sight;
}

void *seen_eye(void);
void eye_from_live(void)
{
    seen_eye();
}
