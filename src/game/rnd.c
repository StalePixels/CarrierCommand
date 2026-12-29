#include "game/rnd.h"
#include "game/state.h"

#define SEED ((uint16_t *)AT(0xB8F2))

uint8_t rnd(void)
{
    uint16_t next = SEED[0] + SEED[1] + SEED[2];

    SEED[0] = SEED[1];
    SEED[1] = SEED[2];
    SEED[2] = next;
    return (uint8_t)((uint8_t)next ^ (uint8_t)(next >> 8)) + rnd_more();
}

#ifndef HOST
uint8_t rnd_more(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    ld l,a
    ret
__endasm;
}
#endif
