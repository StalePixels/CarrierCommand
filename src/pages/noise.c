/* Noise in the window, for a vehicle that is lost or near the limit of its radio. The rules' random numbers are not
 * used here: the picture has a source of its own. */
#include "draw/draw.h"
#include "game/pass.h"

static uint16_t source = 0xACE1;

static uint8_t next(void)
{
    source ^= source << 7;
    source ^= source >> 9;
    source ^= source << 8;
    return (uint8_t)source;
}

/* The rows of the window: in the first third from 16 on, in the second to 47. */
static void row_noise(uint8_t *at, uint8_t gap)
{
    static const uint8_t grey[8] = { 0, 8, 7, 8, 0, 15, 8, 7 };
    static uint8_t *to;
    static uint8_t r, n;

    to = at;
    if (!gap) {
        for (n = 48; n; --n) {
            r = next();
            *to++ = grey[r & 7];
            *to++ = grey[r >> 2 & 7];
            *to++ = grey[r >> 4 & 7];
            *to++ = grey[r >> 5];
        }
        return;
    }
    n = next() & 31;
    while (n < 192) {
        r = next();
        to[n] = grey[r & 7];
        n += 8 + (r >> 3);
    }
}

static void noise_rows(uint8_t gap)
{
    static uint8_t y;

    third_map(0);
    for (y = 16; y != 64; ++y)
        row_noise((uint8_t *)(((uint16_t)y << 8) + 32), gap);
    third_map(1);
    for (y = 0; y != 48; ++y)
        row_noise((uint8_t *)(((uint16_t)y << 8) + 32), gap);
}

void *noise_full(void)
{
    noise_rows(0);
    return 0;
}

void *noise_over(void)
{
    noise_rows(1);
    return 0;
}
