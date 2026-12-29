/* What show.c needs beside src/draw/draw.c on the host: the packed console and how to unpack it. common.py writes
 * console.h from the files of src/panel. */
#include <stdint.h>
#include "console.h"

/* zx7: a bit 0 is a literal; a bit 1 is a length in Elias gamma and a distance of 7 or 11 bits. */
static const uint8_t *in;
static uint8_t mask, value;

static int bit(void)
{
    mask >>= 1;
    if (!mask) {
        mask = 128;
        value = *in++;
    }
    return value & mask ? 1 : 0;
}

void dzx7_turbo(const void *from, void *to)
{
    uint8_t *out = to;

    in = from;
    mask = 0;
    *out++ = *in++;
    for (;;) {
        int bits = 0, length = 1, distance;

        if (!bit()) {
            *out++ = *in++;
            continue;
        }
        while (!bit())
            if (++bits > 15)
                return;
        while (bits--)
            length = length << 1 | bit();
        ++length;
        distance = *in++;
        if (distance & 128) {
            int high = bit() << 3;

            high |= bit() << 2;
            high |= bit() << 1;
            high |= bit();
            distance = (distance & 127 | high << 7) + 128;
        }
        ++distance;
        for (; length; --length, ++out)
            *out = out[-distance];
    }
}
