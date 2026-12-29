/* Start-up, then the title and the game, for ever. docs/engine.md has the parts. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "draw/draw.h"
#include "front/front.h"
#include "game/names.h"
#include "game/pages.h"
#include "game/pass.h"
#include "pages/pages.h"
#include "panel/panel.h"
#include "rules/objects.h"
#include "rules/strategy.h"
#include "sound/play.h"
#include "view/view.h"

#define VECTORS 0xB6E0                  /* 32 bytes, above the stack */
#define PASS_TICKS 9                    /* of 1/50 s: the shortest pass of the original */

#define CALL(work, bank) sp_far16((sp_far16_fn_t)(work), SP_BANK16(bank))
#define RESULT_OF(work, bank) ((uint8_t)(uint16_t)CALL(work, bank))

volatile uint8_t ticks;                 /* 1/50 s, also at 60 Hz */
volatile uint16_t frames;               /* of the display */
uint16_t pictures;                      /* that were made */
uint16_t passes;
static volatile uint8_t waiting;        /* the picture that the next frame shows, or 0 */
static volatile uint8_t showing;        /* the one on the display */
static uint8_t used = 2;                /* pictures in use: the title has two, the game three */
static uint8_t sixty, frame_part;       /* 60 Hz: five frames of six have a tick */
static uint8_t tune_part;
static volatile uint8_t tune_plays;

/* --- the interrupt -------------------------------------------------------- */

static void on_frame(void)
{
    ++frames;
    if (waiting) {
        showing = waiting;
        waiting = 0;
        ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, showing >> 1);
    }
    if (tune_plays) {
        /* 131.8 ticks a second, counted in fiftieths of a tick */
        tune_part += sixty ? 110 : 132;
        while (tune_part >= 50) {
            tune_part -= 50;
            if (!CALL(tune_tick, BANK_SOUND)) {
                tune_plays = 0;
                title_tune = 0;
                break;
            }
        }
    }
    if (sixty && ++frame_part == 6) {
        frame_part = 0;
        return;
    }
    ++ticks;
    CALL(sound_tick, BANK_SOUND);
    CALL(panel_tick, BANK_PANEL);
}

/* --- the pictures --------------------------------------------------------- */

/* The picture that is ready goes on the display with the next frame. The next one to draw on is one that is neither
 * there nor waits. With three there is always one, so the drawing does not wait for the display. */
static void show(void)
{
    static const uint8_t all[3] = { PICTURE_A, PICTURE_B, PICTURE_C };
    static uint8_t i, free;

    while (waiting)
        ;
    waiting = picture;
    do {
        intrinsic_di();
        for (i = 0, free = 0; i != used; ++i)
            if (all[i] != waiting && all[i] != showing)
                free = all[i];
        intrinsic_ei();
    } while (!free);
    picture = free;
    view_page = picture;
    ++pictures;
}

static void panel(void)
{
    CALL(panel_show, BANK_PANEL_2);
}

/* The colours `set`. The card is read, so no interrupt comes. */
static void colours(uint8_t set)
{
    intrinsic_di();
    slots_home();
    load_palette(set, RPC_SELECT_LAYER_2_PALETTE_0);
    intrinsic_ei();
}

/* --- a game --------------------------------------------------------------- */

/* What the window shows when the camera has no view of the world. */
#define TEXT_REPAIR 0xDE5C
#define TEXT_FITTING 0xDE60

static void window(uint8_t part)
{
    static uint8_t world;

    if (PAGE < 5) {
        CALL(front_page, BANK_FRONT);
        page_over();
        return;
    }
    world = !SUB_PAGE || PAGE == 18 || PAGE == 23;
    if (!world || scene == CAMERA_NONE) {
        page_make();
        return;
    }
    if (scene == CAMERA_VIEW) {
        view_make(part);
        if (noise)
            CALL(noise_over, BANK_PAGES_2);
    } else if (scene == CAMERA_LOST)
        CALL(noise_full, BANK_PAGES_2);
    else {
        window_fill(0);
        ink = 15;
        paper = CLEAR;
        text(PAGE_ORIG_4, scene == CAMERA_REPAIR ? TEXT_REPAIR : TEXT_FITTING, 34, 18);
    }
    page_over();
}

/* Pictures until the pass has had its time. The world moves in each of them, a page only once in a pass. */
static void show_pass(uint8_t from)
{
    /* the part of a pass that has gone by, of 256 */
    static const uint8_t parts[PASS_TICKS] = { 0, 28, 57, 85, 114, 142, 171, 199, 228 };
    static uint8_t gone, moves;

    moves = PAGE >= 5 && scene == CAMERA_VIEW && (!SUB_PAGE || PAGE == 18 || PAGE == 23);
    do {
        gone = ticks - from;
        window(parts[gone < PASS_TICKS ? gone : PASS_TICKS - 1]);
        panel();
        show();
        IO_LAYER_2_CONFIG = 0x02;       /* it is off before the first picture of a game */
    } while (moves && (uint8_t)(ticks - from) < PASS_TICKS);
    while ((uint8_t)(ticks - from) < PASS_TICKS)
        ;
}

static void game(uint8_t kind)
{
    static uint8_t from, result;

    intrinsic_di();
    if (kind == TITLE_ACTION)
        start_action();
    else
        start_strategic();
    CALL(front_begin, BANK_FRONT);
    CALL(panel_reset, BANK_PANEL);
    intrinsic_ei();
    lights_off(0, 72);
    VIEW = 1;
    light(9, 1);
    sp_far16_ptr((sp_far16_ptr_fn_t)page_open, 0, SP_BANK16(BANK_PANEL));
    colours(SET_GAME);
    CALL(panel_forget, BANK_PANEL_2);
    view_fresh = 1;
    used = 3;
    from = ticks;
    for (;;) {
        pass_first();
        view_keep();
        show_pass(from);
        /* A slow pass does not make the next ones shorter by more than its own delay. */
        from += PASS_TICKS;
        if ((uint8_t)(ticks - from) >= PASS_TICKS)
            from = ticks;
        result = pass_rest();
        ++passes;
        if (result == PASS_OVER)
            break;
        if (result == PASS_PAUSE) {
            panel();
            show();
            CALL(sound_stop, BANK_SOUND);
            CALL(panel_pause, BANK_PANEL);
            from = ticks;
        }
    }
    CALL(sound_stop, BANK_SOUND);
}

/* --- the title ------------------------------------------------------------ */

static uint8_t title(void)
{
    static uint8_t before, result;

    CALL(title_open, BANK_FRONT);
    while (waiting)
        ;
    used = 2;
    if (picture == PICTURE_C || showing == PICTURE_C) {     /* Layer 2 is off now */
        intrinsic_di();
        showing = PICTURE_A;
        ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, PICTURE_A >> 1);
        picture = view_page = PICTURE_B;
        intrinsic_ei();
    }
    before = ticks;
    for (;;) {
        title_ticks = ticks - before;
        before += title_ticks;
        result = RESULT_OF(title_step, BANK_FRONT);
        if (result >= TITLE_QUIET && tune_plays) {
            tune_plays = 0;
            title_tune = 0;
            CALL(tune_stop, BANK_SOUND);
        }
        if (result >= TITLE_ACTION)
            return result;
        if (result == TITLE_TUNE) {
            intrinsic_di();
            CALL(tune_start, BANK_SOUND);
            tune_part = 0;
            title_tune = 1;
            tune_plays = 1;
            intrinsic_ei();
        }
        if (result == TITLE_STILL || result == TITLE_QUIET)
            intrinsic_halt();
        else
            show();
    }
}

/* All of the original's memory, bank by bank, with the finished pictures. */
static const uint8_t groups[] = {
    GROUP_ORIG0, GROUP_ORIG3, GROUP_ORIG4, GROUP_ORIG6, GROUP_ORIG7, GROUP_ICONS, GROUP_ICONS2
};

int main(void)
{
    static uint8_t i;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);  /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    for (i = 0; i != sizeof groups; ++i)
        load_group(groups[i]);
    ZXN_NEXTREG(REG_GLOBAL_TRANSPARENCY_COLOR, 0xE3);
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0);
    draw_start();
    orig_map(PAGE_ORIG_2);
    memcpy((void *)STATE_AT, ORIG(STATE_AT), STATE_LENGTH);
    OVER_COUNT = 30;                    /* the original sets it on its way to the first title */
    slots_home();
    showing = PICTURE_A;
    picture = view_page = PICTURE_B;
    view_start();
    CALL(panel_start, BANK_PANEL_2);
    CALL(options_read, BANK_FRONT);
    sixty = ZXN_READ_REG(REG_PERIPHERAL_1) >> 2 & 1;
    sp_irq_im2_on((void *)VECTORS, on_frame);
    for (;;)
        game(title());
}
