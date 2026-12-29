/* The rules of the things alone on the Next, for next.py. The probe puts the original's banks and a state in
 * memory, sets `job`, and takes the time between the two writes to `running`. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "rules/objects.h"

volatile uint8_t job, running, ready;   /* job 1: objects_pass, 2: fire_pass, 3: nothing */
uint8_t rnd_byte, in_sight;

uint8_t rnd_more(void)
{
    return rnd_byte;
}

uint8_t sight_found(void)
{
    return in_sight;
}

void eye_from_live(void)
{
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    ready = 1;
    for (;;) {
        while (!job)
            ;
        running = 1;
        if (job == 1)
            objects_pass();
        else if (job == 2)
            fire_pass();
        job = 0;
        running = 0;                    /* the probe sets the next job here */
    }
}
