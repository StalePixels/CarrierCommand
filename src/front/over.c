/* The end of a game (0x881C of the original), and the start of one. */
#include "front/inside.h"

#define BOX_PASSES 30

void *over_step(void)
{
    if (!(--OVER_COUNT & 0x80)) {
        CLICKS_OFF = 1;
        return RESULT(OVER_BOX);
    }
    OVER_COUNT = BOX_PASSES;
    return RESULT(OVER_TITLE);
}

void *front_begin(void)
{
    LAST_SUB(1) = 0;
    VIEW = 0xFF;
    PAGE = 0xFF;
    layer2_off();
    return 0;
}
