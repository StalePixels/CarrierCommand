/* The panel alone on the Next: it opens each page on both pictures, and writes how long each part takes in lines of
 * the display (1824 T-states at 28 MHz, 312 a frame). test/panel/next.py reads the results. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "spooge.h"
#include "game/pages.h"
#include "draw/draw.h"
#include "panel/panel.h"

#define PANEL SP_BANK16(BANK_PANEL)
#define DRAWING SP_BANK16(BANK_PANEL_2)

void fire(void) { }

static volatile uint16_t frames;
static volatile uint8_t ticking;
static uint16_t tick_most;

static uint16_t line(void)
{
    uint8_t high = ZXN_READ_REG(0x1E), low = ZXN_READ_REG(0x1F);

    return (uint16_t)(high & 1) << 8 | low;
}

static void frame_tick(void)
{
    uint16_t from, to;

    ++frames;
    if (!ticking)
        return;
    from = line();
    sp_far16((sp_far16_fn_t)panel_tick, PANEL);
    to = line();
    if (to < from)
        to += 312;
    if (to - from > tick_most)
        tick_most = to - from;
}

static uint16_t now(void)
{
    uint16_t f, l;

    do {
        f = frames;
        l = line();
    } while (f != frames);
    /* the interrupt comes at line 248 of the count in 1E and 1F, or before it: only the sum counts */
    return f * 312 + (l + 64) % 312;
}

struct {
    char name[9];
    uint16_t open[25][2];       /* the first picture after an entry, and the second one */
    uint16_t still[25];         /* nothing changed */
    uint16_t pass[25];          /* a pass with other values */
    uint16_t click, tick, start;
    volatile uint8_t done;
} results = { "PANELTIM" };

static uint16_t show(uint8_t first)
{
    uint16_t from;

    picture = first;
    while (line() > 20)
        ;
    from = now();
    sp_far16((sp_far16_fn_t)panel_show, DRAWING);
    return now() - from;
}

static void open(uint8_t page)
{
    uint16_t sub = page % 5;

    VIEW = page / 5;
    memset(lights, 0, sizeof lights);
    light(8 + VIEW, 1);
    sp_far16_ptr(page_open, (void *)sub, PANEL);
}

static uint8_t table[32 + 32];
volatile uint8_t ask, done;
uint8_t answer;

int main(void)
{
    static uint8_t page;
    static uint16_t from;
    uint8_t *vectors = (uint8_t *)(((uint16_t)table + 31) & 0xFFE0);

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_ORIG0);
    load_group(GROUP_ORIG4);
    load_group(GROUP_ICONS);
    load_group(GROUP_ICONS2);
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    draw_start();
    orig_map(PAGE_ORIG_2);
    memcpy((void *)0xB700, ORIG(0xB700), 0x900);
    LIVE = CARRIER_AT;
    PAGE = 255;
    NEAR_ISLAND = 3;
    picture = PICTURE_B;
    sp_irq_im2_on(vectors, frame_tick);
    from = now();
    sp_far16((sp_far16_fn_t)panel_start, DRAWING);
    results.start = now() - from;
    sp_far16((sp_far16_fn_t)panel_reset, PANEL);
    for (page = 2; page != 25; ++page) {
        if (page == 4 || (page > 11 && page < 15) || page == 3)
            continue;
        open(page);
        results.open[page][0] = show(PICTURE_A);
        results.open[page][1] = show(PICTURE_B);
        results.still[page] = show(PICTURE_A);
        CARRIER->speed = page;
        CARRIER->heading += 700;
        CARRIER_FUEL -= 2;
        ISLAND_DISTANCE = page;
        CARRIER->x.high += 100;
        READOUT_TURN = 1;
        message(page & 1 ? 0xDF9C : 0xDEB3);
        sp_far16((sp_far16_fn_t)panel_readout, PANEL);
        message_pass();
        results.pass[page] = show(PICTURE_A);
    }
    /* a click on an icon of the bottom part, with the interrupt at work */
    open(6);
    ticking = 1;
    show(PICTURE_A);
    show(PICTURE_B);
    CLICK_X = 70;
    CLICK_Y = 140;
    FIRE_STATE = 1;
    from = now();
    sp_far16((sp_far16_fn_t)panel_click, PANEL);
    results.click = now() - from;
    for (page = 0; page != 100; ++page)
        intrinsic_halt();
    open(5);
    message(0xDF9C);
    message_pass();
    show(PICTURE_B);
    show(PICTURE_A);
    ticking = 0;
    ZXN_NEXTREG(0x12, 9);
    IO_LAYER_2_CONFIG = 2;
    results.tick = tick_most;
    results.done = 1;
    /* then the cases of test/panel/next.lua: it writes the state and `ask`, and waits for `done` */
    for (;;) {
        while (!ask)
            ;
        intrinsic_di();
        answer = 0;
        switch (ask) {
        case 1:
            answer = (uint8_t)(uint16_t)sp_far16((sp_far16_fn_t)panel_click, PANEL);
            break;
        case 2:
            sp_far16((sp_far16_fn_t)panel_tick, PANEL);
            break;
        case 3:
            sp_far16((sp_far16_fn_t)panel_keys, PANEL);
            break;
        case 4:
            message_pass();
            break;
        case 5:
            sp_far16((sp_far16_fn_t)panel_readout, PANEL);
            break;
        case 6:
            picture = PICTURE_A;
            sp_far16((sp_far16_fn_t)panel_forget, DRAWING);
            ++page_new;
            sp_far16((sp_far16_fn_t)panel_show, DRAWING);
            break;
        case 7:                         /* another state on the same picture */
            ++panel_change;
            ++radar_new;
            sp_far16((sp_far16_fn_t)panel_show, DRAWING);
            break;
        }
        ask = 0;
        done = 1;
    }
}
