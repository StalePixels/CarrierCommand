/* The sound alone, for next.py. `stage` says what plays. `mark` is 1 before sound_tick and 2 after it,
 * 3 before a tune_tick and 4 after it. The interrupt can come while another bank is in slot 2. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/names.h"
#include "game/pages.h"
#include "sound/play.h"

#define VEHICLE 0xBDA0

volatile uint8_t mark, stage, hz60;
volatile uint8_t ticks;
volatile uint8_t slots_wrong;
static uint8_t sixth, tune;
static uint16_t part;
static uint8_t table_room[63];

static void on_frame(void)
{
    uint8_t slot = ZXN_READ_MMU2();

    if (tune) {
        part += TUNE_TICKS_10S;
        while (part >= (hz60 ? 600 : 500)) {
            part -= hz60 ? 600 : 500;
            mark = 3;
            sp_far16(tune_tick, BANK_SOUND * 2);
            mark = 4;
        }
    }
    if (hz60 && ++sixth == 6) {
        sixth = 0;
    } else {
        mark = 1;
        sp_far16(sound_tick, BANK_SOUND * 2);
        mark = 2;
        ++ticks;
    }
    if (ZXN_READ_MMU2() != slot)
        slots_wrong = 1;
}

static void wait(uint8_t n)
{
    n += ticks;
    while (ticks != n)
        ZXN_WRITE_MMU2(PICTURE_B);
}

static void vehicle(uint8_t type, uint8_t speed)
{
    thing_t *v = (thing_t *)VEHICLE;

    v->type = type;
    v->speed = speed;
    v->fuel = 1;
    v->state = 2;
    VIEW = 4;
}

/* The page of the tune, from the disk: sectors of 512 bytes. */
static void tune_load(void)
{
    static const uint16_t sectors[9] = { 24064, 20480, 21504, 22528, 26880, 27904, 28928, 25344, 26368 };
    static orig_read_t r;
    uint8_t n;

    for (n = 0; n != 9; ++n) {
        r.pos = sectors[n];
        r.len = 512;
        r.page = PAGE_ORIG_4;
        r.off = (uint16_t)n << 9;
        sp_far8_ptr(orig_read, &r, SPO_PAGE_DISK);
    }
}

int main(void)
{
    static const uint8_t start[12] = { 18, 32, 128, 7, 30, 0, 0, 1, 30, 35, 31, 96 };
    uint8_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    sp_far8(boot_run, SPO_PAGE_BOOT);
    tune_load();
    memset((void *)STATE_AT, 0, STATE_LENGTH);
    SOUND_ON = 1;
    VEHICLE_LIVE = 1;
    LIVE = VEHICLE;
    CARRIER_FUEL = 1;
    hz60 = ZXN_READ_REG(REG_PERIPHERAL_1) & 0x04;
    stage = 100;
    sp_irq_im2_on((void *)(((uint16_t)table_room + 31) & 0xFFE0), on_frame);
    for (n = 0; n != 12; ++n) {         /* each effect alone */
        if (!start[n])
            continue;
        wait(3);
        stage = n + 1;
        U8(0xB9F2 + n) = start[n];
        wait(start[n] + 2);
    }
    stage = 13;
    vehicle(10, 60);
    wait(20);
    stage = 14;
    vehicle(12, 20);
    wait(20);
    stage = 15;                         /* all together, with the Manta */
    vehicle(10, 60);
    for (n = 0; n != 12; ++n)
        U8(0xB9F2 + n) = start[n];
    SOUND_NOISE_LEVEL = SOUND_STOPPED = 0;
    wait(130);
    wait(3);
    stage = 19;                         /* a Manta hits the ground */
    SOUND_HIT = 32;
    SOUND_EXPLOSION = 128;
    SOUND_SCRAPE = 17;
    SOUND_ALARM = 96;
    wait(130);
    VIEW = 0;
    stage = 16;
    sp_far16(tune_start, BANK_SOUND * 2);
    tune = 1;
    for (n = 0; n != 10; ++n)
        wait(200);
    tune = 0;
    stage = 17;
    sp_far16(sound_stop, BANK_SOUND * 2);
    stage = 18;
    SOUND_STOPPED = 1;
    wait(3);
    stage = 20;
    for (;;)
        ;
}
