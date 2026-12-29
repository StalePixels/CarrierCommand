/* Once, when the pictures are in RAM. And what unpacks our own picture. */
#include <string.h>
#include "panel/panel.h"
#include "panel/pictures.h"
#include "panel/inside.h"
#include "draw/draw.h"
#include "game/pages.h"
#ifndef HOST
#include <arch/zxn.h>
#include <compress/zx7.h>
#endif

#ifdef HOST
#define WORK host_picture[picture]
void dzx7_turbo(const void *from, void *to);
#define THIRD(n) host_picture[picture + 2 * (n)]
#else
#define WORK ((uint8_t *)0)
#define THIRD(n) ((uint8_t *)0)
#endif

extern uint8_t console0_zx7[], console1_zx7[], console2_zx7[];  /* packed */

void console_put(uint8_t third) FASTCALL
{
    third_map(third);
    dzx7_turbo(third == 0 ? console0_zx7 : third == 1 ? console1_zx7 : console2_zx7, THIRD(third));
}

/* The columns of a picture of the original, by its place in bank 5. */
static uint8_t columns(uint16_t from)
{
    switch (from) {
    case 0x3200: return 5;                              /* arrows */
    case 0x32C8: return 1;                              /* pause */
    case 0x3400: return 3;                              /* program */
    case 0x3430: case 0x3700: case 0x3740: return 4;    /* clear, resource, strategy */
    case 0x34B0: case 0x3500: case 0x3550: case 0x3600: case 0x3650: return 5;  /* the fitting bay */
    }
    return 2;
}

/* The original has its icons as cells of 8x8, one after the other, and so has the picture that the loader makes. Here
 * the cells go side by side, and the index gets the real size, so picture_put can draw them. The work space is
 * the first page of the hidden picture. */
static void icon_arrange(uint8_t number)
{
    picture_t *p;
    const uint8_t *from;
    uint8_t *to, *image;
    static uint8_t wide, across, cell, row;
    static uint16_t offset, size;

    orig_map(PAGE_PICTURES);
    p = PICTURES + number;
    if (p->width != 8)
        return;                                         /* done before */
    wide = number < PICS_ICONS2 ? columns(p->from) : 2;
    size = 8 * p->height;
    offset = p->offset;
    p->width = wide << 3;
    p->height /= wide;
    orig_map(p->page);
    image = (uint8_t *)PICTURE_AT(offset);
    third_map(0);
    memcpy(WORK, image, size);
    from = WORK;
    across = 0;
    for (cell = size >> 6; cell; --cell) {
        to = image + (across << 3);
        for (row = 0; row != 8; ++row, from += 8, to += wide << 3)
            memcpy(to, from, 8);
        if (++across == wide) {
            across = 0;
            image += wide << 6;
        }
    }
}

#ifndef HOST
/* Pattern 0: the pointer, 8x8, in the upper left of 16x16. Its two colours are black and white. */
static void pointer_load(void)
{
    const picture_t *p;
    const uint8_t *from;
    static uint8_t x, y, v, control;

    orig_map(PAGE_PICTURES);
    p = PICTURES + PIC_ICONS_POINTER;
    y = p->page;
    from = PICTURE_AT(p->offset);
    orig_map(y);
    IO_SPRITE_SLOT = 0;
    for (y = 0; y != 16; ++y)
        for (x = 0; x != 16; ++x) {
            v = CLEAR;
            if (x < 8 && y < 8 && *from++ != CLEAR)
                v = from[-1] == 15 ? 255 : 0;
            IO_SPRITE_PATTERN = v;
        }
    control = ZXN_READ_REG(REG_PALETTE_CONTROL);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, (control & 0x8F) | 0x20);     /* the first palette of the sprites */
    ZXN_NEXTREG(REG_PALETTE_INDEX, 0);
    ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 255);
    ZXN_NEXTREG(REG_PALETTE_VALUE_8, 255);
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, control);
    ZXN_NEXTREG(REG_SPRITE_TRANSPARENCY_INDEX, CLEAR);
    ZXN_NEXTREGA(REG_SPRITE_LAYER_SYSTEM, ZXN_READ_REG(REG_SPRITE_LAYER_SYSTEM) | 1);
}
#endif

void panel_start(void)
{
    static uint8_t i;

    for (i = PIC_ICONS_POINTER + 1; i != PICS_ICONS2 + PICS_ICONS2_COUNT; ++i)
        icon_arrange(i);
#ifndef HOST
    pointer_load();
#endif
    panel_forget();
}
