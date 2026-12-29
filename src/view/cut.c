#include "picture.h"

/* A face or a line that goes through the near plane or far off the screen: it is cut in space by the
 * planes of the view, so that all of it is on the screen. This is rare. */

typedef struct {
    int16_t x, y, z;
    uint8_t sides;              /* 1 left, 2 right, 4 above, 8 below: it is just there, where a plane cut */
} spot_t;

const uint8_t *cut_at;
uint8_t cut_head;
static spot_t spots_1[12], spots_2[12];

/* How far a point is inside plane n. */
static int16_t inside(const spot_t *p, uint8_t n)
{
    int16_t w = (p->z >> 2) + (p->z >> 3);

    switch (n) {
    case 0: return p->z - near_z;
    case 1: return w + p->x;
    case 2: return w - p->x;
    case 3: return (w >> 1) + p->y;
    }
    return (w >> 1) - p->y;
}

static int16_t share_of(int16_t a, int16_t b)
{
    return (int16_t)(((int32_t)a << 14) / b);
}

static uint8_t seen(int32_t v, int16_t z, int16_t middle, uint8_t low, uint8_t high)
{
    int16_t p = middle + (int16_t)((v << 8) / z);

    return p < low ? low : p > high ? high : (uint8_t)p;
}

/* Are the corners clockwise on the screen? */
static uint8_t area(const uint8_t *p, uint8_t n)
{
    const uint8_t *q = p + 2, *r = p + 4, *s = n > 3 ? p + 6 : p;

    return (int32_t)((int16_t)r[0] - p[0]) * ((int16_t)s[1] - q[1]) > (int32_t)((int16_t)r[1] - p[1]) * ((int16_t)s[0] - q[0]);
}

void face_cut(void)
{
    const uint8_t *at = cut_at;
    uint8_t head = cut_head;
    static uint8_t n, i, plane, count;
    static int16_t from, to, share;
    static spot_t *out, *spots, *others;
    const spot_t *p, *q;
    const int16_t *d;
    uint8_t *item = list_end, *put, *low;

    n = head & FACE_CORNERS;
    spots = spots_1;
    others = spots_2;
    for (i = 0, out = spots; i != n; ++i, ++out) {
        d = deep + (at[i] >> 1);
        out->x = d[0];
        out->y = d[1];
        out->z = d[2];
        out->sides = 0;
    }
    for (plane = 0; plane != 5; ++plane) {
        p = spots + (n - 1);
        q = spots;
        out = others;
        count = 0;
        from = inside(p, plane);
        for (i = 0; i != n; ++i, ++q) {
            to = inside(q, plane);
            if ((from ^ to) < 0) {
                /* from the outer one, whichever way the face goes: neighbours then meet */
                if (to < 0) {
                    share = share_of(-to, from - to);
                    out->x = q->x + scale(p->x - q->x, share);
                    out->y = q->y + scale(p->y - q->y, share);
                    out->z = q->z + scale(p->z - q->z, share);
                } else {
                    share = share_of(-from, to - from);
                    out->x = p->x + scale(q->x - p->x, share);
                    out->y = p->y + scale(q->y - p->y, share);
                    out->z = p->z + scale(q->z - p->z, share);
                }
                out->sides = p->sides & q->sides;
                if (!plane)
                    out->z = near_z;
                else
                    out->sides |= 1 << (plane - 1);
                ++out;
                ++count;
            }
            if (to >= 0) {
                *out++ = *q;
                ++count;
            }
            p = q;
            from = to;
        }
        n = count;
        others = spots;
        spots = spots == spots_1 ? spots_2 : spots_1;
        if (n < 2)
            return;
    }
    put = item + 2;
    for (i = 0, p = spots; i != n; ++i, ++p) {
        *put++ = p->sides & 1 ? LEFT : p->sides & 2 ? RIGHT : seen(p->x, p->z, MIDDLE_X, LEFT, RIGHT);
        *put++ = p->sides & 4 ? TOP : p->sides & 8 ? BOTTOM : seen(p->y, p->z, MIDDLE_Y, TOP, BOTTOM);
    }
    if (head & FACE_LINE) {
        /* Its ends are two of the points. The others are the same as one of them. */
        put = item + 4;
        for (i = 1; i != n; ++i, put += 2)
            if (put[0] != item[2] || put[1] != item[3])
                break;
        if (i == n)
            put = item + 4;
        item[4] = put[0];
        item[5] = put[1];
        item[0] = ITEM_LINE;
        item[1] = face_colour;
        list_end = item + 6;
        return;
    }
    if (n < 3)
        return;
    if (!area(item + 2, n)) {
        if (!(head & FACE_BOTH))
            return;
        for (low = item + 2, put -= 2; low < put; low += 2, put -= 2) { /* the other way round */
            i = low[0];
            low[0] = put[0];
            put[0] = i;
            i = low[1];
            low[1] = put[1];
            put[1] = i;
        }
        put = item + 2 + 2 * n;
    }
    *put++ = item[2];
    *put++ = item[3];
    item[0] = ITEM_SMALL | n;
    item[1] = face_colour;
    face_shown = 1;
    list_end = put;
}
