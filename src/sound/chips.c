/* The three AY chips: what is in them, and who has them. */
#include <string.h>
#include "sound/inside.h"
#include "sound/play.h"

#ifdef HOST
void port_select(uint8_t value);
void port_register(uint8_t number, uint8_t value);
uint8_t port_mode(void);
void port_mode_set(uint8_t value);
#else
#include <arch/zxn.h>
#define port_select(value) (IO_FFFD = (value))
#define port_register(number, value) (IO_FFFD = (number), IO_BFFD = (value))
#define port_mode() ZXN_READ_REG(REG_PERIPHERAL_3)
#define port_mode_set(value) ZXN_WRITE_REG(REG_PERIPHERAL_3, (value))
#endif

#define CHIP_0 0xFF                     /* chip n is this less n: both sides of it are on */
#define TURBOSOUND 0x02                 /* of NextReg 0x08 */
#define ORDER_ACB 0x20

chip_t want[3];
/* WORKAROUND(z88dk #3217): the plain form is  static chip_t have[3];
 * An index into an array in a 16K bank gives a warning; one through a pointer does not. */
static chip_t body_have[3];
static chip_t *have = body_have;
static uint8_t taken, mode;

void chip_quiet(uint8_t chip) FASTCALL
{
    uint8_t *w = want[chip].r;

    w[MIXER] = ALL_OFF;
    w[VOLUME] = w[VOLUME + 1] = w[VOLUME + 2] = 0;
}

#ifdef HOST
void chip_send(uint8_t chip) FASTCALL
{
    const uint8_t *w = want[chip].r;
    uint8_t *h = have[chip].r;
    uint8_t n, v;

    port_select((uint8_t)(CHIP_0 - chip));
    for (n = 0; n != REGISTERS; ++n) {
        v = *w++;
        if (v != *h) {
            *h = v;
            port_register(n, v);
        }
        ++h;
    }
}
#else
/* The same: it runs three times a tick. */
void chip_send(uint8_t chip) __naked FASTCALL
{
    (void)chip;
__asm
    ld a,0xFF
    sub l
    ld bc,0xFFFD
    out (c),a
    ld e,l
    ld d,14
    mul d,e
    ld hl,_want
    add hl,de
    push hl
    ld hl,_body_have
    add hl,de
    pop de
    ld b,14
send_next:
    ld a,(de)
    cp (hl)
    jr nz,send_write
send_same:
    inc de
    inc hl
    djnz send_next
    ret
send_write:
    ld (hl),a
    push de
    push bc
    ld d,a
    ld a,14
    sub b                       ; the number of the register
    ld bc,0xFFFD
    out (c),a
    ld b,0xBF
    out (c),d
    pop bc
    pop de
    jr send_same
__endasm;
}
#endif

void chip_again(uint8_t chip) FASTCALL
{
    have[chip].r[SHAPE] = 0xFF;         /* no shape */
}

void chip_select(void)
{
    port_select(CHIP_0);
}

static void send_all(void)
{
    chip_send(2);
    chip_send(1);
    chip_send(0);                       /* it stays selected */
}

static void silence(void)
{
    memset(want, 0, sizeof want);
    chip_quiet(0);
    chip_quiet(1);
    chip_quiet(2);
}

uint8_t chips_take(void)
{
    uint8_t i, *w = want[0].r, *h = have[0].r;

    if (taken)
        return 0;
    taken = 1;
    mode = port_mode();
    port_mode_set((uint8_t)((mode | TURBOSOUND) & ~ORDER_ACB));
    silence();
    for (i = sizeof want; i; --i)       /* nothing is known of the chips: all is written */
        *h++ = (uint8_t)~*w++;
    send_all();
    return 1;
}

void *sound_stop(void)
{
    uint8_t state = irq_off();

    tune_on = 0;
    if (taken) {
        silence();
        send_all();
        port_mode_set(mode);
        taken = 0;
    }
    irq_back(state);
    return 0;
}
