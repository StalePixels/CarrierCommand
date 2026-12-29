/* The view for the rest of the program: in main memory. */
#include <arch/zxn.h>
#include "game/pages.h"
#include "mem/mem.h"
#include "picture.h"
#include "seen.h"

uint8_t view_page = PICTURE_B, view_part, view_fresh = 1;
uint8_t fill_first;
uint16_t view_angle;

#define PAGE_FILL (2 * BANK_VIEW_FILL)
#define PAGE_SEEN (2 * BANK_VIEW_FILL + 1)

/* A function of a bank, or of page fill when `bank` is 0, with the two pages of tables in MMU2 and MMU3. */
static void view_call(void *(*work)(void), uint8_t bank)
{
    uint8_t old_2 = ZXN_READ_MMU2(), old_3 = ZXN_READ_MMU3();

    ZXN_WRITE_MMU2(PAGE_VIEW_TABLES);
    ZXN_WRITE_MMU3(PAGE_VIEW_TABLES + 1);
    if (bank)
        sp_far16(work, 2 * bank);
    else
        sp_far8(work, PAGE_FILL);
    ZXN_WRITE_MMU2(old_2);
    ZXN_WRITE_MMU3(old_3);
}

void view_start(void)
{
    view_call(start_make, BANK_VIEW_KEEP);
    view_call(back_start, 0);
    sp_far8(fill_start, PAGE_FILL);
    sp_far8(seen_start, PAGE_SEEN);
}

void view_keep(void)
{
    view_call(keep_make, BANK_VIEW);
    view_call(pass_make, BANK_VIEW_KEEP);
}

void view_make(uint8_t part) FASTCALL
{
    view_part = part;
    view_call(place_all, BANK_VIEW_KEEP);
    view_call(scene_make, BANK_VIEW);
    view_call(back_make, 0);
    sp_far8(fill_make, PAGE_FILL);
}

void view_title(uint16_t angle) FASTCALL
{
    view_angle = angle;
    fill_first = 64;
    view_call(title_make, BANK_VIEW);
    sp_far8(fill_over, PAGE_FILL);
}
