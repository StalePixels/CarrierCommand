/* The test program of the view. It works when the test asks: the test writes the state, then `ask`, and goes
 * on when `done` is written. 1: a picture with view_part. 2: view_keep. 3: the title. 4: what the rules need. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game/pages.h"
#include "mem/mem.h"
#include "spooge.h"
#include "view/view.h"
#include "view/seen.h"

volatile uint8_t ask, done, value;
volatile uint16_t angle;

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_MEMORY);
    load_group(GROUP_MEMORY5);
    load_palette(SET_GAME, RPC_SELECT_LAYER_2_PALETTE_0);
    view_start();
    ask = 0;
    done = 0xA5;
    for (;;) {
        while (!ask)
            ;
        switch (ask) {
        case 1: view_make(value); break;
        case 2: view_keep(); break;
        case 3: view_title(angle); break;
        case 4: sp_far8(view_seen, 2 * BANK_VIEW_FILL + 1); break;
        case 5: value = (uint8_t)(uint16_t)sp_far8(seen_sight, 2 * BANK_VIEW_FILL + 1); break;
        }
        ask = 0;
        done = 0x5A;
    }
}
