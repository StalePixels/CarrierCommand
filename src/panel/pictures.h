/* The finished pictures of the icons and of the console. */
#ifndef PANEL_PICTURES_H
#define PANEL_PICTURES_H

#include <stdint.h>
#include "disk/pics.h"

/* The index of the pictures: pic_t of disk.h, in the page SPO_PAGE_PICS of spooge.h. */
#define PAGE_PICTURES 42
typedef struct {
    uint8_t page;
    uint16_t offset, width, height;
    uint8_t flags;
    uint16_t from;              /* the original: its address less that of its bank */
} PACKED picture_t;
#define PICTURES ((picture_t *)ORIG(0))                 /* when PAGE_PICTURES is mapped */
#define PICTURE_AT(offset) ORIG(offset)                 /* a finished picture, when its page is */

void console_put(uint8_t third) FASTCALL;               /* a third of our own picture, on `picture` */
void radar_put(void);
uint16_t degrees(uint16_t heading) FASTCALL;            /* 0 to 359 */

#endif
