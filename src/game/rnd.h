/* Random numbers: three words of the state, mixed with a byte that never repeats. In main memory. */
#ifndef RND_H
#define RND_H

#include <stdint.h>

uint8_t rnd(void);
uint8_t rnd_more(void);         /* the Z80's R register. A test has its own */

#endif
