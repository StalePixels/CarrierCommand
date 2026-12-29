/* The ports of the keyboard, the joystick and the mouse. The tests have their own port_in. */
#ifndef PORTS_H
#define PORTS_H

#include <stdint.h>

#ifdef HOST
extern uint8_t port_in(uint16_t port);
#define interrupts_off() ((void)0)
#define interrupts_on() ((void)0)
#else
#include <z80.h>
#include <intrinsic.h>
#define port_in(port) z80_inp(port)
#define interrupts_off() intrinsic_di()
#define interrupts_on() intrinsic_ei()
#endif

#define ROW(high) port_in((uint16_t)(high) << 8 | 0xFE)
#define KEMPSTON 0x001F
#define MOUSE_BUTTONS 0xFADF
#define MOUSE_X 0xFBDF
#define MOUSE_Y 0xFFDF

uint8_t key_down(uint16_t pair) FASTCALL;       /* a pair of the state: row, mask */
uint8_t fire_down(void);

#endif
