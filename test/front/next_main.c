/* The front alone on the Next, for next.py. A Lua probe writes the number of a job and its arguments, and waits
 * until the number is 0 again. The job then left `result`. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "draw/draw.h"
#include "front/inside.h"
#include "panel/panel.h"

#define FRONT(f) (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)(f), SP_BANK16(BANK_FRONT))
#define NAMED(f) (uint8_t)(uint16_t)sp_far16_ptr((sp_far16_ptr_fn_t)(f), job_name, SP_BANK16(BANK_FRONT))

volatile uint8_t job, result, leave, quiet, ready;
volatile uint16_t frames, pictures;
volatile uint8_t late;                  /* pictures of the title that took more than one frame */
char job_name[9];
static uint8_t table_room[63];

static void on_frame(void)
{
    ++frames;
    if (!quiet)
        sp_far16((sp_far16_fn_t)panel_tick, SP_BANK16(BANK_FRONT));
}

/* A plain hull in place of the carrier. */
void view_title(uint16_t angle) FASTCALL
{
    uint8_t wide = 10 + ((uint8_t)(angle >> 8) & 63);

    box(128 - wide, 76, wide << 1, 9, 100);
    box(122, 66, 12, 10, 106);
}

static void show(void)
{
    static uint16_t last;
    uint16_t now = frames;

    if (now != last)
        ++late;
    while (frames == now)
        ;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, picture >> 1);
    picture = picture == PICTURE_A ? PICTURE_B : PICTURE_A;
    last = frames;
    ++pictures;
}

static void title(void)
{
    uint8_t r;
    uint16_t before;

    FRONT(title_open);
    pictures = 0;
    before = frames;
    for (;;) {
        title_ticks = (uint8_t)(frames - before);
        before = frames;
        r = FRONT(title_step);
        result = r;
        if (r >= TITLE_ACTION || leave)
            break;
        if (r == TITLE_TUNE)
            title_tune = 1;
        if (r == TITLE_STILL)
            intrinsic_halt();
        else
            show();
    }
}

static void page(void)
{
    box(0, 0, 0, 192, 8);
    show();
    box(0, 0, 0, 192, 8);
    intrinsic_di();
    slots_home();
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    intrinsic_ei();
    while (!leave) {
        FRONT(front_page);
        show();
    }
}

int main(void)
{
    intrinsic_di();
    memset((void *)0xB600, 0xA5, 0xA0);     /* the probe looks for the deepest use of the stack */
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    result = (uint8_t)(uint16_t)sp_far8(boot_run, SPO_PAGE_BOOT);
    result |= load_group(GROUP_BANK2) | load_group(GROUP_BANK4) | load_group(GROUP_BANK5);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    draw_start();
    orig_map(PAGE_ORIG_2);
    memcpy((void *)STATE_AT, ORIG(STATE_AT), STATE_LENGTH);
    sp_irq_im2_on((void *)(((uint16_t)table_room + 31) & 0xFFE0), on_frame);
    for (;;) {
        ready = 1;
        while (!job)
            ;
        leave = 0;
        switch (job) {
        case 1:
            result = NAMED(card_save);
            break;
        case 2:
            result = NAMED(card_load);
            break;
        case 3:
            result = NAMED(card_delete);
            break;
        case 4:
            FRONT(card_list);
            break;
        case 5:
            FRONT(options_read);
            break;
        case 6:
            title();
            break;
        case 7:
            page();
            break;
        }
        job = 0;
    }
}
