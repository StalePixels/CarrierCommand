#include <string.h>
#ifndef HOST
#include <arch/zxn.h>
#include "game/pages.h"
#endif
#include "seen.h"

/* All sums here are of 16 bits and all shifts round down, as in the original: the rules
 * compare these numbers, so they must be its own. docs/map.md has the formulas. */

#define MOST_NODES 24
#define NEAR U16(0xB735)
#define MODE U8(0xB755)
#define ISLAND_SEEN U8(0xB902)
#define CARRIER_LOW U8(0xB96F)
#define NODES U8(0xB722)
#define RADAR_USED U8(0xB966)
#define OWN_DEPTH U16(0xBB3E)
#define ENEMY_DEPTH U16(0xBB4A)
#define DEPTHS 0xBB3C           /* a word for each type from 0 */

uint8_t seen_table[1536];
uint16_t seen_look;

typedef struct {
    uint16_t key;
    uint16_t thing;
} node_t;

typedef struct {
    int16_t x, y, z;
} spot_t;

static node_t nodes[MOST_NODES];        /* the farthest first */

/* The camera: sines and cosines of its angles, all of them below 0. */
static int8_t pitch_s, pitch_c, head_s, head_c, roll_s, roll_c;
static int16_t pitch_fs, pitch_fc, head_fs, head_fc, roll_fs, roll_fc;
static uint8_t tilts;           /* the camera is an aircraft */

/* The island: its place, and the vectors to two of its corners. They keep their values
 * when it is out of range. */
static spot_t island, to_a, to_b;

static int8_t sine(uint8_t a)
{
    return (int8_t)seen_table[SEEN_SINE + a];
}

/* With half a step more when bit 7 of the angle is set. */
static int8_t sine_half(uint16_t a)
{
    uint8_t i = a >> 8;

    if (!(a & 0x80))
        return sine(i);
    return (int8_t)(((int16_t)sine(i) + sine((uint8_t)(i + 1))) >> 1);
}

static uint16_t quarter(uint8_t i)
{
    return seen_table[SEEN_FINE_LOW + i] | (uint16_t)seen_table[SEEN_FINE_HIGH + i] << 8;
}

/* 16384 is 1. */
static int16_t fine(uint16_t a)
{
    uint8_t i = (uint8_t)(a >> 6), half = (uint8_t)a & 0x20;
    uint16_t v;

    if (!(a & 0x4000)) {
        v = quarter(i);
        if (half)
            v = i == 255 ? 16384 : (uint16_t)(v + quarter(i + 1)) >> 1;
    } else if (!i)
        v = 16384;
    else {
        i = -i;
        v = quarter(i);
        if (half)
            v = (uint16_t)(v + quarter(i - 1)) >> 1;
    }
    return a & 0x8000 ? -(int16_t)v : (int16_t)v;
}

/* Two numbers turned by an angle with sine s and cosine c. The results. */
static int16_t turn_p, turn_q;

static void turn_7(int16_t p, int16_t q, int8_t s, int8_t c)
{
    turn_p = seen_16(p, c) + seen_16(q, s);
    turn_q = seen_16(q, c) - seen_16(p, s);
}

static uint8_t turn_carry;      /* the sum of turn_p went over 65535 */

static void turn_14(int16_t p, int16_t q, int16_t s, int16_t c)
{
    uint16_t a = (uint16_t)seen_14(c, p), b = (uint16_t)seen_14(s, q);

    turn_p = (int16_t)(a + b);
    turn_carry = (uint16_t)(a + b) < a;
    turn_q = seen_14(c, q) - seen_14(s, p);
}

static void camera_sines(void)
{
    uint8_t a = -(uint8_t)EYE->pitch;
    uint16_t h;

    tilts = EYE->flags & 8;
    pitch_s = sine(a);
    pitch_c = sine(a + 64);
    pitch_fs = fine((uint16_t)a << 8);
    pitch_fc = fine(((uint16_t)a << 8) + 0x4000);
    h = -EYE->heading;
    head_s = sine_half(h);
    head_c = sine_half(h + 0x4000);
    head_fs = fine(h);
    head_fc = fine(h + 0x4000);
    a = -(uint8_t)EYE->turn;
    roll_s = sine(a);
    roll_c = sine(a + 64);
    roll_fs = fine((uint16_t)a << 8);
    roll_fc = fine(((uint16_t)a << 8) + 0x4000);
}

static spot_t at;               /* a place, first from the camera in the world, then as seen */

static void see_7(void)
{
    turn_7(at.x, at.z, head_s, head_c);
    at.x = turn_p;
    at.z = turn_q;
    if (!tilts)
        return;
    turn_7(at.y, at.z, pitch_s, pitch_c);
    at.z = turn_q;
    turn_7(at.x, turn_p, roll_s, roll_c);
    at.x = turn_p;
    at.y = turn_q;
}

static void see_14(void)
{
    turn_14(at.x, at.z, head_fs, head_fc);
    at.x = turn_p;
    at.z = turn_q;
    if (!tilts)
        return;
    turn_14(at.y, at.z, pitch_fs, pitch_fc);
    at.z = turn_q;
    turn_14(at.x, turn_p, roll_fs, roll_fc);
    at.x = turn_p;
    at.y = turn_q;
}

/* The place of a thing from the camera, in `at`. A far one is turned at half its size. */
static void see(const thing_t *t, uint8_t is_fine)
{
    uint8_t distant = !(t->flags & 0x20);

    if (distant) {
        at.x >>= 1;
        at.y >>= 1;
        at.z >>= 1;
    }
    if (is_fine)
        see_14();
    else
        see_7();
    if (distant) {
        at.x = (int16_t)((uint16_t)at.x << 1);
        at.y = (int16_t)((uint16_t)at.y << 1);
        at.z = (int16_t)((uint16_t)at.z << 1);
    }
}

/* a - b when it fits in 16 bits. */
static uint8_t fits;

static int16_t apart(const place_t *a, const place_t *b)
{
    int16_t high = a->high - b->high;
    uint8_t low = a->low - b->low;

    if (a->low < b->low)
        --high;
    if ((int8_t)(high >> 8) != ((int8_t)high < 0 ? -1 : 0))
        fits = 0;
    return (int16_t)((uint16_t)high << 8 | low);
}

static uint16_t square(int16_t v)
{
    int8_t h = v >> 8;

    return (uint16_t)((int16_t)h * h);
}

/* The place in the world from the camera, and the range. 0: it is too far. */
static uint8_t range_of(thing_t *t)
{
    uint16_t r;
    uint8_t range;

    fits = 1;
    at.x = apart(&t->x, &EYE->x);
    if (!fits)
        return 0;
    at.z = apart(&t->y, &EYE->y);
    if (!fits)
        return 0;
    t->flags |= 0x80;
    r = square(at.x) + square(at.z);
    if (r >= 0x4000)
        return 0;
    range = r >> 6;
    if (range >= 0xC2)
        return 0;
    t->flags |= 0x40;
    if (range < 0x2F)
        t->flags |= 0x20;
    t->range = range;
    at.y = EYE->height - t->height;
    return 1;
}

/* It comes in range below `in`, and goes out above `out`. */
static uint8_t gate(thing_t *t, uint8_t in, uint8_t out)
{
    if (!(t->flags & 4)) {
        if (t->range >= in)
            return 0;
        t->flags |= 4;
        return 1;
    }
    if (out >= t->range)
        return 1;
    t->flags &= ~4;
    return 0;
}

/* Is a ball of radius r between the sides of the view? `whole`: its centre must be beyond the near plane. */
static uint8_t between(int16_t x, int16_t z, uint16_t r, uint8_t whole)
{
    uint16_t a = x < 0 ? -(uint16_t)x : (uint16_t)x;
    int16_t q;

    if (whole) {
        if (z < 0 || (uint16_t)z <= NEAR)
            return 0;
    } else if (z < 0 && (uint32_t)r + (uint16_t)z < 65536UL)
        return 0;
    if (a & 0x4000)
        return 0;
    q = z >> 2;
    q = (int16_t)((uint16_t)(q >> 1) + (uint16_t)q + r) >> 1;
    return (int16_t)((uint16_t)q - (a >> 1)) >= 0;
}

/* Into the order: a larger key is drawn first, and of equal ones the first that came. */
static void put(const thing_t *t, uint16_t key)
{
    node_t *n;
    uint8_t i;

    if (NODES == MOST_NODES)
        return;
    i = NODES;
    n = nodes + i;
    for (; i && n[-1].key < key; --i, --n)
        *n = n[-1];
    n->key = key;
#ifdef HOST
    n->thing = (uint16_t)((const uint8_t *)t - mem);
#else
    n->thing = (uint16_t)t;
#endif
    ++NODES;
}

static void put_place(const thing_t *t, int16_t z)
{
    put(t, z < 0 ? 1 : (uint16_t)z);
}

/* The original's picture of the radar changes only with a thing on it. */
static void radar(const thing_t *t)
{
    if (t->type != 1 || t->side & 1)
        RADAR_USED = 1;
}

/* The vectors to the island's corners, 3968 long, as seen. */
static void island_vectors(void)
{
    uint16_t h = EYE->heading + 0x2000;
    int16_t c = seen_16(fine(h + 0x4000) >> 1, 62), s = seen_16(fine(h) >> 1, 62);

    if (!tilts) {
        to_a.x = c;
        to_a.z = s;
        to_b.x = s;
        to_b.z = -c;
        to_a.y = to_b.y = 0;
        return;
    }
    turn_14(0, s, pitch_fs, pitch_fc);
    to_a.z = turn_q;
    turn_14(c, turn_p, roll_fs, roll_fc);
    to_a.x = turn_p;
    to_a.y = turn_q;
    turn_14(0, -c, pitch_fs, pitch_fc);
    to_b.z = turn_q;
    turn_14(s, turn_p, roll_fs, roll_fc);
    to_b.x = turn_p;
    to_b.y = turn_q;
}

/* The place of a building that is drawn goes to a fixed record. */
static void building_place(const thing_t *t)
{
    const uint8_t *levels = AT(U16(0xB95A));
    thing_t *to;

    if (t->type == 3) {
        to = THING(2);
        to->seen_x = (int16_t)(-to_b.x >> 1) + island.x;
        to->seen_y = (int16_t)(-to_b.y >> 1) + island.y;
        to->seen_z = (int16_t)(-to_b.z >> 1) + island.z;
    } else if (t->type > 3 && t->type < 7 && !(levels[4] & 0x40)) {
        to = THING(3);
        to->seen_x = (int16_t)((to_a.x + to_b.x) >> 2) + island.x;
        to->seen_y = (int16_t)((to_a.y + to_b.y) >> 2) + island.y;
        to->seen_z = (int16_t)((to_a.z + to_b.z) >> 2) + island.z;
    }
}

static void see_island(thing_t *t)
{
    if (!gate(t, 0xBE, 0xC1)) {
        RADAR_USED = 0;
        return;
    }
    see(t, 1);
    island = at;
    if (between(at.x, at.z, 5000, 0))
        ISLAND_SEEN = 1;
    else if (MODE != 5)
        return;
    island_vectors();
    if (MODE == 5)
        RADAR_USED = 5;
}

static void see_mountain(thing_t *t)
{
    int16_t z = (int16_t)(-to_a.z >> 1) + island.z, x = (int16_t)(-to_a.x >> 1) + island.x;

    U16(DEPTHS + 4) = z;
    /* Only the high bytes of x and z, for the radar. */
    ((uint8_t *)&t->seen_x)[1] = (uint16_t)x >> 8;
    ((uint8_t *)&t->seen_z)[1] = (uint16_t)z >> 8;
    radar(t);
    if (ISLAND_SEEN && between(x, z, 2000, 0))
        put_place(t, z);
}

static void see_centre(thing_t *t)
{
    int16_t z = (int16_t)(-to_b.z >> 1) + island.z, x = (int16_t)(-to_b.x >> 1) + island.x;

    t->seen_y = EYE->height - 80;
    U16(DEPTHS + 6) = z;
    t->seen_x = x;
    t->seen_z = z;
    radar(t);
    if (ISLAND_SEEN && between(x, z, 600, 0))
        put_place(t, z);
}

static void see_base(thing_t *t)
{
    int16_t x, z;

    if (!ISLAND_SEEN)
        return;
    t->seen_y = EYE->height - U16(0xB9C2 + 2 * (t->type - 3));
    z = (int16_t)((to_a.z + to_b.z) >> 2) + island.z;
    x = (int16_t)((to_a.x + to_b.x) >> 2) + island.x;
    U16(DEPTHS + 2 * t->type) = z;
    t->seen_x = x;
    t->seen_z = z;
    if (between(x, z, 300, 0))
        put_place(t, z);
}

static int16_t mean(int16_t a, int16_t b)
{
    return (int16_t)(a + b) >> 1;
}

/* The middle of a carrier's tower from four corners of its hull: up at the front right and at
 * the back right, down at the front right, and up at the back left. */
static int16_t tower_middle(int16_t v4, int16_t v5, int16_t v6, int16_t v7)
{
    int16_t p = mean(mean(v4, v5), v6), across = 2 * mean(v4, v6);

    return mean(mean(mean(v7, v6), p) + across, mean(p, v5));
}

static void see_tower(const thing_t *t, int16_t *x, int16_t *z)
{
    static int16_t x0, z0, x1, z1, x4, z4, c0, s0, c1, s1;
    uint16_t a = EYE->heading + 0x3000 - t->heading, b = EYE->heading - 0x3000 - t->heading;

    c0 = seen_16(fine(a + 0x4000) >> 1, 13);
    s0 = seen_16(fine(a) >> 1, 13);
    if (tilts) {
        turn_14(48, s0, pitch_fs, pitch_fc);
        z0 = turn_q;
        turn_14(c0, turn_p, roll_fs, roll_fc);
        x0 = turn_p;
        b -= turn_carry;
        c1 = seen_16(fine(b + 0x4000) >> 1, 13);
        s1 = seen_16(fine(b) >> 1, 13);
        turn_14(48, s1, pitch_fs, pitch_fc);
        z1 = turn_q;
        turn_14(c1, turn_p, roll_fs, roll_fc);
        x1 = turn_p;
        turn_14(-48, s0, pitch_fs, pitch_fc);
        z4 = turn_q;
        turn_14(c0, turn_p, roll_fs, roll_fc);
        x4 = turn_p;
    } else {
        x0 = x4 = c0;
        z0 = z4 = s0;
        x1 = seen_16(fine(b + 0x4000) >> 1, 13);
        z1 = seen_16(fine(b) >> 1, 13);
    }
    *x = tower_middle(x4, x1 + (x4 - x0), -x0, -x1);
    *z = tower_middle(z4, z1 + (z4 - z0), -z0, -z1);
}

static void see_carrier(thing_t *t)
{
    static int16_t x, z;
    uint8_t low;
    int16_t key;

    if (!gate(t, 0x93, 0x96))
        return;
    see(t, 1);
    t->seen_x = at.x;
    t->seen_y = at.y;
    t->seen_z = at.z;
    radar(t);
    if (t->side & 1)
        ENEMY_DEPTH = at.z;
    else
        OWN_DEPTH = at.z;
    if (!between(at.x, at.z, 1000, 0))
        return;
    low = (uint16_t)EYE->height < 96;
    CARRIER_LOW = low;
    t->fuel = low;                      /* byte 24 */
    key = at.z + (low ? -800 : 800);
    put(t, key < 0 ? 2 : key);
    if (!(t->side & 1) && U16(0xB8F9) == 0xBD20) {
        t->fuel |= 8 | 2;
        return;
    }
    see_tower(t, &x, &z);
    x += at.x;
    z += at.z;
    if (between(x, z, 140, 1))
        put(t, z);
    else
        t->fuel |= 2;
    if (!(t->fuel & 2))
        t->fuel |= 4;                   /* it has two parts */
}

/* Is it on the deck of the player's carrier? A fault of the original: where the distance in x belongs in
 * the sum, it has the low word of the thing's own y. So the test is right only near some places. */
static uint8_t on_deck(const thing_t *t)
{
    const thing_t *c = THING(1);
    int16_t x, z;
    uint16_t a, b;

    if ((uint16_t)t->height >= 96)
        return 0;
    fits = 1;
    x = apart(&c->x, &t->x);
    z = apart(&c->y, &t->y);
    if (!fits || x < -1024 || x > 1023 || z < -1024 || z > 1023)
        return 0;
    x = (int16_t)(t->y.low | (uint16_t)t->y.high << 8);
    a = x < 0 ? -(uint16_t)x : (uint16_t)x;
    b = z < 0 ? -z : z;
    return (uint16_t)(a < b ? (a >> 1) + b : (b >> 1) + a) < 800;
}

static void see_small(thing_t *t)
{
    uint16_t key;

    if (!gate(t, 0x2D, 0x2F))
        return;
    see(t, 0);
    t->seen_x = at.x;
    t->seen_y = at.y;
    t->seen_z = at.z;
    if (t->type != 8)
        radar(t);
    if (!between(at.x, at.z, 150, 1))
        return;
    key = at.z;
    if (on_deck(t)) {
        if (!CARRIER_LOW)
            key += 820;
        else if (OWN_DEPTH >= key) {
            key -= 820;
            if (key & 0x8000)
                key = 1;
        }
    }
    put(t, key);
}

void *view_seen(void)
{
    static uint8_t i;
    static thing_t *t;

    camera_sines();
    NODES = 0;
    ISLAND_SEEN = 0;
    t = THING(0);
    for (i = 0; i != THINGS; ++i, ++t) {
        t->flags &= 0x1F;
        if ((t->flags & 3) != 1)
            continue;
        if (!(t->flags & 0x10) && !range_of(t)) {
            if (!t->type)
                RADAR_USED = 0;
            continue;
        }
        switch (t->type) {
        case 0: see_island(t); break;
        case 1: see_carrier(t); break;
        case 2: see_mountain(t); break;
        case 3: see_centre(t); break;
        case 4: case 5: case 6: see_base(t); break;
        default: see_small(t);
        }
    }
    for (i = 0; i != NODES; ++i)
        building_place((const thing_t *)AT(nodes[i].thing));
    return 0;
}

void *seen_clear(void)
{
    memset(&island, 0, sizeof island);
    memset(&to_a, 0, sizeof to_a);
    memset(&to_b, 0, sizeof to_b);
    return 0;
}

/* 2 * v - v / 4 for the high byte or the low byte of the sines. */
static int16_t behind(int8_t v)
{
    return 2 * v - (v >> 2);
}

static void place_less(place_t *p, int16_t n)
{
    uint8_t low = p->low, less = (uint8_t)n;

    p->low = low - less;
    p->high -= (n >> 8) + (low < less);
}

/* The camera on the carrier is behind the middle of the ship, also when it looks to a side. */
void *seen_eye(void)
{
    uint8_t group = U8(0xB753);
    uint16_t ship;

    memcpy(EYE, AT(U16(0xB8F9)), 14);
    seen_look = 0;
    if (EYE->type != 1)
        return 0;
    ship = EYE->heading;
    if (group != 1) {
        seen_look = group == 2 ? U16(0xBB4F) : U16(0xB904);
        EYE->heading += seen_look;
    }
    place_less(&EYE->x, behind(sine_half(ship)));
    place_less(&EYE->y, behind(sine_half(ship + 0x4000)));
    EYE->height += 120;
    return 0;
}

/* --- the sight ------------------------------------------------------------------------------ */

/* 256 * log2(v), from the top 8 bits of v. */
static uint16_t logarithm(uint16_t v)
{
    uint8_t n = 0;

    if (v & 0x8000)             /* no place is so deep: only one behind the camera */
        if (!((v &= 0x7FFF) & 0x6000))
            n = 5, v = v >> 5 & 255;
    while (v > 255) {
        v >>= 1;
        ++n;
    }
    return (seen_table[SEEN_LOG_LOW + v] | (uint16_t)seen_table[SEEN_LOG_HIGH + v] << 8) + ((uint16_t)n << 8);
}

/* 256 * n / d. */
static int16_t over(int16_t n, uint16_t d)
{
    uint16_t a = n < 0 ? -(uint16_t)n : (uint16_t)n, v;
    uint8_t high;

    a = logarithm(a) + 0x800 - logarithm(d);
    if (a & 0x8000)
        return 0;
    high = a >> 8;
    v = 256 + seen_table[SEEN_POWER + (uint8_t)a];
    if (high >= 15)
        v = 16100;
    else if (high >= 8)
        v <<= high - 8;
    else
        v = v >> (8 - high);
    return n < 0 ? -(int16_t)v : (int16_t)v;
}

static const uint8_t sizes[] = { 0, 0, 0, 120, 150, 130, 120, 0, 0, 50, 60, 60, 60, 0, 50, 45, 30, 20, 20, 20, 70 };

void *seen_sight(void)
{
    uint8_t i;
    static const thing_t *t;
    static uint16_t wide, z, off;
    static int16_t depth, x, y;

    for (i = NODES; i--;) {
        t = (const thing_t *)AT(nodes[i].thing);
        U16(0xB9BF) = nodes[i].thing;
        U8(0xB9C1) = t->type;
        if (t->type == 1) {
            if (!(t->side & 1))
                continue;
        } else if (!sizes[t->type])
            continue;
        if (nodes[i].thing == U16(0xB8F9))
            continue;
        depth = t->seen_z;
        wide = over(t->type == 1 ? 600 : sizes[t->type], depth) + 8;
        z = depth;
        if (MODE == 10)
            z >>= U8(0xB8FF);
        x = over(t->seen_x, z) + 96 - S16(0xB9BB);
        off = x < 0 ? -x : x;
        if (off >= wide)
            continue;
        y = over(t->seen_y, z) + 48 - S16(0xB9BD);
        off = y < 0 ? -y : y;
        if (off < wide)
            return (void *)1;
    }
    return 0;
}

#ifdef HOST
int16_t seen_16(int16_t v, int8_t a)
{
    return (int16_t)(((int32_t)v * a) >> 7);
}

int16_t seen_14(int16_t s, int16_t v)
{
    int32_t a = s < 0 ? -s : s, b = (v < 0 ? -v : v) & 0x3FFF;

    a = a * b >> 14;
    return (int16_t)((s ^ v) < 0 ? -a : a);
}
#else
void *seen_start(void)
{
    uint8_t old = ZXN_READ_MMU7();

    ZXN_WRITE_MMU7(PAGE_ORIG_5);                        /* 0x4000 to 0x5FFF at 0xE000 */
    memcpy(seen_table + SEEN_LOG_LOW, (const uint8_t *)0xFD00, 768);
    ZXN_WRITE_MMU7(PAGE_ORIG_5 + 1);                    /* 0x6000 to 0x7FFF */
    memcpy(seen_table, (const uint8_t *)0xEB00, 768);
    ZXN_WRITE_MMU7(old);
    return 0;
}
#endif
