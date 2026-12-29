/* Arithmetic, bearings and ranges. In main memory. */
#include "rules/common.h"
#include "draw/draw.h"

#define SINES 0x6D00                    /* bank 5: 256 signed bytes, 127 at 64 */
#define LOG_LOW 0x5D00                  /* bank 5: 256 * log2(n) */
#define LOG_HIGH 0x5E00
#define POWERS 0x5F00                   /* bank 5: 256 * 2^(n / 256) - 256 */
#define BEARING_1 0xE921                /* bank 0: limits for ratios of 1, 2, 3 and 4 */
#define BEARING_2 0xE91B
#define BEARING_3 0xE918
#define BEARING_4 0xE916

uint8_t table8(uint8_t page, uint16_t at)
{
    orig_map(page);
    return *ORIG(at);
}

int8_t sign(int8_t v)
{
    if (!v)
        return 0;
    return v < 0 ? -1 : 1;
}

uint8_t size8(int8_t v)
{
    return v < 0 ? (uint8_t)-v : (uint8_t)v;
}

int16_t product(int8_t a, int8_t b)
{
    return ((int16_t)a * b + 64) >> 7;
}

void sines_byte(uint8_t angle, int8_t *sine, int8_t *cosine)
{
    orig_map(PAGE_ORIG_5);
    *sine = (int8_t)ORIG(SINES)[angle];
    *cosine = (int8_t)ORIG(SINES)[(uint8_t)(angle + 64)];
}

/* A half step is the mean of two entries, rounded down. */
void sines(uint16_t angle, int8_t *sine, int8_t *cosine)
{
    uint8_t i = angle >> 8;
    int8_t next_sine, next_cosine;

    sines_byte(i, sine, cosine);
    if ((uint8_t)angle & 128) {
        sines_byte(i + 1, &next_sine, &next_cosine);
        *sine = ((int16_t)*sine + next_sine) >> 1;
        *cosine = ((int16_t)*cosine + next_cosine) >> 1;
    }
}

int32_t place(const place_t *p)
{
    return (int32_t)p->high * 256 + p->low;
}

void place_put(place_t *p, int32_t v)
{
    p->low = (uint8_t)v;
    p->high = (int16_t)(v >> 8);
}

/* 65536 / 6 is 10922 and two thirds. */
int32_t island_place(int8_t unit)
{
    uint8_t size = size8(unit);
    int32_t v = (int32_t)size * 10922 + ((uint16_t)size << 1) / 3;

    return unit < 0 ? -v : v;
}

/* 256 times the logarithm of v. The bits below the first eight are lost. 0 gives -4096. */
static int16_t logarithm(uint16_t v)
{
    static uint8_t shifts;

    for (shifts = 0; v > 255; v >>= 1)
        ++shifts;
    return (int16_t)(ORIG(LOG_LOW)[v] | (uint16_t)ORIG(LOG_HIGH)[v] << 8) + ((uint16_t)shifts << 8);
}

/* The angle from the longer side, 0 to 32, for large >= small. */
static uint8_t octant(uint16_t large, uint16_t small)
{
    static int16_t power;
    static uint16_t ratio;              /* large / small, 256 is 1 */
    static uint8_t whole, part, angle, left;
    static uint16_t list;
    static const uint8_t *limit;

    if (large == 0x8000)                /* a fault: -32768 has no positive form */
        return small == 0 || small == 0x8000 ? 0 : 32;
    orig_map(PAGE_ORIG_5);
    power = logarithm(large) - logarithm(small);        /* 0 or more */
    if ((uint8_t)(power >> 8) >= 7)
        return 0;
    ratio = (uint16_t)(256 + ORIG(POWERS)[(uint8_t)power]) << (uint8_t)(power >> 8);
    whole = ratio >> 8;
    part = (uint8_t)ratio;
    switch (whole) {
    case 1: list = BEARING_1; angle = 19; left = 13; break;
    case 2: list = BEARING_2; angle = 13; left = 6; break;
    case 3: list = BEARING_3; angle = 10; left = 3; break;
    case 4: list = BEARING_4; angle = 8; left = 2; break;
    case 5: return part < 94 ? 8 : 7;
    case 6: return part < 55 ? 7 : 6;
    default:
        if (whole < 9)
            return 5;
        if (whole < 12)
            return 4;
        if (whole < 16)
            return 3;
        if (whole < 27)
            return 2;
        return whole < 81;
    }
    orig_map(PAGE_ORIG_0);
    for (limit = ORIG(list); left && part < *limit; --left, ++limit)
        ++angle;
    return angle;
}

uint8_t angle_of(int16_t dx, int16_t dy)
{
    uint16_t width = dx < 0 ? -(uint16_t)dx : (uint16_t)dx;
    uint16_t height = dy < 0 ? -(uint16_t)dy : (uint16_t)dy;
    uint8_t up;                         /* from the x axis */

    up = width >= height ? octant(width, height) : 64 - octant(height, width);
    if (dx >= 0)
        return dy >= 0 ? 64 - up : 64 + up;
    return dy >= 0 ? up - 64 : (uint8_t)-up - 64;
}

/* b - a, in the 24 bits of a place. */
static int32_t difference(const place_t *a, const place_t *b)
{
    int32_t d = place(b) - place(a);

    if (d > 0x7FFFFFL)
        d -= 0x1000000L;
    else if (d < -0x800000L)
        d += 0x1000000L;
    return d;
}

static uint8_t bearing(const thing_t *from, const place_t *x, const place_t *y)
{
    int32_t dx = difference(&from->x, x), dy = difference(&from->y, y);

    while (dx != (int16_t)dx || dy != (int16_t)dy) {
        dx >>= 1;
        dy >>= 1;
    }
    return angle_of((int16_t)dx, (int16_t)dy);
}

uint8_t bearing_to(const thing_t *from, const thing_t *to)
{
    return bearing(from, &to->x, &to->y);
}

uint8_t bearing_to_point(const thing_t *from, const point_t *to)
{
    return bearing(from, &to->x, &to->y);
}

static uint8_t closer(const place_t *a, const place_t *b)
{
    int32_t d = difference(a, b);

    if (d < 0)
        d = -d;
    return d < (int32_t)RANGE_LIMIT;
}

uint8_t near_place(const thing_t *t, const place_t *x, const place_t *y, uint16_t limit)
{
    RANGE_LIMIT = limit;
    return closer(&t->x, x) && closer(&t->y, y);
}

uint8_t near_thing(const thing_t *t, const thing_t *other, uint16_t limit)
{
    return near_place(t, &other->x, &other->y, limit);
}

uint8_t near_point(const thing_t *t, const point_t *point, uint16_t limit)
{
    return near_place(t, &point->x, &point->y, limit);
}
