/* What the files of the sound share. */
#ifndef SOUND_INSIDE_H
#define SOUND_INSIDE_H

#include <stdint.h>
#include "game/state.h"

/* The registers of an AY chip. */
#define NOISE 6
#define MIXER 7                         /* a bit that is 0 is on: 0 to 2 tone, 3 to 5 noise */
#define VOLUME 8                        /* and the next two. 16: by the envelope */
#define ENVELOPE 11                     /* its period, 16 bits */
#define SHAPE 13                        /* a write starts the envelope again */
#define REGISTERS 14
#define ALL_OFF 0x3F

/* Channels A, B and C are at the left, in the middle and at the right. */
#define LEFT 0
#define MIDDLE 1
#define RIGHT 2

typedef struct {
    uint8_t r[REGISTERS];
} chip_t;

extern chip_t want[3];                  /* what the chips get at the next chip_send */
extern uint8_t tune_on;

uint8_t chips_take(void);               /* 1: the sound did not have them. They are silent now */
void chip_send(uint8_t chip) FASTCALL;  /* the registers that are not the same as in the chip */
void chip_select(void);                 /* chip 0, for whoever comes next */
void chip_again(uint8_t chip) FASTCALL; /* the next chip_send writes SHAPE, also when it is the same */
void chip_quiet(uint8_t chip) FASTCALL; /* in want */

#ifdef HOST
uint8_t irq_off(void);
void irq_back(uint8_t state);
#else
#include <z80.h>
#include <intrinsic.h>
static uint8_t irq_off(void)
{
    uint8_t state = z80_get_int_state();

    intrinsic_di();
    return state;
}
#define irq_back(state) z80_set_int_state(state)
#endif

#endif
