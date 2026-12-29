/* The test program of the pages. A probe puts the original's banks and a state in RAM, then writes `ask`. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "draw/draw.h"
#include "game/names.h"
#include "pages/pages.h"
#include "mem/mem.h"
#include "spooge.h"

volatile uint8_t ask, done;

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    ask = 0;
    done = 0xA5;
    for (;;) {
        while (!ask)
            ;
        switch (ask) {
        case 1: draw_start(); break;
        case 2: page_facts(); break;
        case 3: page_make(); break;
        case 4: page_over(); break;
        }
        ask = 0;
        done = 0x5A;
    }
}
