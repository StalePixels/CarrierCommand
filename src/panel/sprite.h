/* The pointer: sprite 0. */
#ifndef PANEL_SPRITE_H
#define PANEL_SPRITE_H

#ifdef HOST
#define pointer_put() ((void)0)
#else
#include <arch/zxn.h>
/* The attributes go through the NextRegs, so the port of the sprites stays free for others. The left edge of
 * Layer 2 is x 32 of the sprites, and its top y 32. */
#define pointer_put() do { \
        ZXN_NEXTREG(0x34, 0); \
        ZXN_NEXTREGA(0x35, POINTER_X + 32); \
        ZXN_NEXTREGA(0x36, POINTER_Y + 32); \
        ZXN_NEXTREGA(0x37, POINTER_X >= 224); \
        ZXN_NEXTREGA(0x38, pointer_shown ? 0x80 : 0); \
    } while (0)
#endif

#endif
