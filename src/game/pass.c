#include "game/pass.h"
#include "game/names.h"
#include "game/pages.h"
#include "game/rnd.h"
#include "front/front.h"
#include "pages/pages.h"
#include "panel/panel.h"
#include "rules/objects.h"
#include "rules/strategy.h"
#include "view/seen.h"

#ifdef HOST
#define FAR(work, bank) work()
#define FAR8(work, page) work()
#else
#include "mem/mem.h"
#define FAR(work, bank) sp_far16((sp_far16_fn_t)(work), SP_BANK16(bank))
#define FAR8(work, page) sp_far8((sp_far8_fn_t)(work), page)
#endif
#define PAGE_SEEN (2 * BANK_VIEW_FILL + 1)

uint8_t scene, noise;

uint8_t sight_found(void)
{
    return (uint8_t)(uint16_t)FAR8(seen_sight, PAGE_SEEN);
}

void eye_from_live(void)
{
    FAR8(seen_eye, PAGE_SEEN);
}

/* Noise when the bit of the unit is set. Both bytes are cleared for the pass to come. */
static void radio(void)
{
    uint8_t bits;

    noise = 0;
    if (PAGE == 15)
        bits = (uint8_t)COMMS_WARNING;
    else if (PAGE == 20)
        bits = COMMS_WARNING >> 8;
    else
        return;
    bits >>= (((thing_t *)AT(LIVE))->side & 3) - 1;
    if (!(bits & 1))
        return;
    noise = 1;
    rnd();
    COMMS_WARNING = 0;
}

void pass_first(void)
{
    static uint8_t page_was;

    if (page_new != page_was) {
        page_was = page_new;
        FAR8(seen_clear, PAGE_SEEN);
    }
    if (PAGE < 5) {
        page_facts();
        return;
    }
    scene = camera();
    stick_to_vehicle();
    if (scene == CAMERA_VIEW)
        FAR8(view_seen, PAGE_SEEN);
    page_facts();
    if (scene != CAMERA_VIEW)
        return;
    FAR(panel_readout, BANK_PANEL);
    radio();
}

uint8_t pass_rest(void)
{
    uint8_t pause;

    if (GAME_ENDS && (uint8_t)(uint16_t)FAR(over_step, BANK_FRONT) == OVER_TITLE)
        return PASS_OVER;
    TICKS_IN_PASS = 0;
    if (PAGE >= 5) {
        camera_back();
        objects_pass();
        FAR(map_drag, BANK_PAGES_2);
        fire_pass();
        FAR(panel_keys, BANK_PANEL);
    }
    pause = (uint8_t)(uint16_t)FAR(panel_click, BANK_PANEL);
    message_pass();
    return pause ? PASS_PAUSE : PASS_ON;
}
