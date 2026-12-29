#include <string.h>
#ifndef HOST
#include <arch/zxn.h>
#include "game/pages.h"
#endif
#include "picture.h"

/* Once, at the start: the models of the original in the form that points.asm reads. The original's
 * programs make the points of a model from the corners of a box: the bytes below do the same here. */

#ifdef HOST
extern uint8_t orig_0[16384];
#define ORIG(a) (orig_0[(a) - 0xC000])
#else
#define ORIG(a) (*(const uint8_t *)((a) - 0xC000))      /* its bank 0, in MMU0 and MMU1 */
#endif

#define MOST_POINTS 42
#define UPRIGHT 0xF86A          /* the box stands on the ground. The other kind lies along the flight */
#define FRAME_CENTRE 0xCAFA
#define BASE_FRAME 7            /* bytes from the end of the points of a base to its lines */

#ifdef HOST
model_t models[MODELS];
#endif

static int16_t raw[MOST_POINTS][3];     /* small things in 1/16 of a unit, others in 1/4 */
static uint8_t used[MOST_POINTS], use_count;
static uint8_t place[MOST_POINTS];      /* 8 * its corner, 255: not used */
static uint8_t *to;

static uint16_t word_at(uint16_t a)
{
    return ORIG(a) | (uint16_t)ORIG(a + 1) << 8;
}

/* The point program at `a`. Gives the address after it. */
static uint16_t program(uint16_t a)
{
    static int16_t p[3];
    static uint8_t n, op, k;
    int16_t *q;

    for (n = ORIG(a++); n; --n) {
        op = ORIG(a++);
        q = raw[op & 63];
        op >>= 6;
        for (k = 0; k != 3; ++k)
            switch (op) {
            case 0: p[k] = q[k]; break;
            case 1: q[k] = p[k]; break;
            case 2: p[k] = (p[k] + q[k]) >> 1; break;
            default: p[k] += q[k];
            }
    }
    return a;
}

static void point_set(uint8_t n, int16_t x, int16_t y, int16_t z)
{
    raw[n][0] = x;
    raw[n][1] = y;
    raw[n][2] = z;
}

/* The box of a small thing, then its program. */
static void small_points(uint16_t a)
{
    int16_t c, s, h = ORIG(a + 4) << 4;
    uint8_t angle = ORIG(a + 3);        /* 256 is a full turn, at most 64 */

    s = (int16_t)(((int32_t)sine_table[angle] * (ORIG(a + 2) << 4) + 8192) >> 14);
    c = (int16_t)(((int32_t)sine_table[64 + angle] * (ORIG(a + 2) << 4) + 8192) >> 14);
    if (word_at(a) == UPRIGHT) {
        point_set(0, c, h, s);
        point_set(1, c, h, -s);
        point_set(2, -c, h, -s);
        point_set(3, -c, h, s);
        point_set(4, c, -h, s);
        point_set(5, c, -h, -s);
        point_set(6, -c, -h, -s);
        point_set(7, -c, -h, s);
    } else {
        point_set(0, c, s, h);
        point_set(1, -c, s, h);
        point_set(2, -c, -s, h);
        point_set(3, c, -s, h);
        point_set(4, c, s, -h);
        point_set(5, -c, s, -h);
        point_set(6, -c, -s, -h);
        point_set(7, c, -s, -h);
    }
    program(a + 5);
}

#define PLATE_SIDE 11223        /* 4 * 3968 * the sine of 45 degrees */
#define UP 3840                 /* 4 * 960 */

/* The way up and the four ways to the corners of the island, less by powers of 2. */
static void land_points(uint8_t up, uint8_t plan)
{
    int16_t d = PLATE_SIDE >> plan;

    point_set(37, 0, -(UP >> up), 0);
    point_set(38, d, 0, d);
    point_set(39, d, 0, -d);
    point_set(40, -d, 0, -d);
    point_set(41, -d, 0, d);
}

#define SHIP_AHEAD 3075         /* 4 * 832 * the cosine and the sine of 22.5 degrees */
#define SHIP_SIDE 1274
#define SHIP_UP 192             /* 4 * 48 */

static void ship_box(void)
{
    point_set(34, SHIP_SIDE, SHIP_UP, SHIP_AHEAD);
    point_set(35, SHIP_SIDE, SHIP_UP, -SHIP_AHEAD);
    point_set(36, -SHIP_SIDE, SHIP_UP, -SHIP_AHEAD);
    point_set(37, -SHIP_SIDE, SHIP_UP, SHIP_AHEAD);
    point_set(38, SHIP_SIDE, -SHIP_UP, SHIP_AHEAD);
    point_set(39, SHIP_SIDE, -SHIP_UP, -SHIP_AHEAD);
    point_set(40, -SHIP_SIDE, -SHIP_UP, -SHIP_AHEAD);
    point_set(41, -SHIP_SIDE, -SHIP_UP, SHIP_AHEAD);
}

static void solid_points(const recipe_t *r, uint8_t n)
{
    uint8_t up = 4, plan = 4;

    switch (r->source) {
    case PLATE:                         /* flat */
        land_points(0, 0);
        point_set(37, 0, 0, 0);
        break;
    case MOUNTAIN:
        land_points(0, 0);
        break;
    case CENTRE:
        land_points(3, 4);
        break;
    case BASE:
        if (n == M_RESOURCE) {
            up = 2;
            plan = 5;
        }
        land_points(up, plan);
        break;
    default:
        ship_box();
        if (r->source == TOWER) {
            program(0xC412);            /* leaves the foot of the tower in 29 to 33 */
            memmove(raw[34], raw[29], sizeof raw[0] * 5);
        }
    }
    program(r->record);
}

static void more_points(const more_t *m)
{
    static uint8_t k;

    for (; m->to; ++m)
        for (k = 0; k != 3; ++k)
            raw[m->to][k] = raw[m->a][k] + (int16_t)(((int32_t)(raw[m->b][k] - raw[m->a][k]) * m->share) >> 6);
}

static void use(uint8_t n)
{
    if (place[n] == 255) {
        place[n] = use_count << 3;
        used[use_count++] = n;
    }
}

/* The bytes of a face in a text, with its head. */
static uint8_t text_length(const uint8_t *t)
{
    return *t == T_NEAR ? 1 : *t == T_PART ? 4 : 2 + (*t & FACE_CORNERS);
}

static uint8_t plain_count;     /* the points of a far one */

static void find_used(const uint8_t *t)
{
    static uint8_t i, n;

    plain_count = 255;
    for (; *t; t += n) {
        n = text_length(t);
        if (*t == T_NEAR) {
            plain_count = use_count;
            continue;
        }
        for (i = *t == T_PART ? 1 : 2; i != n; ++i)
            use(t[i]);
        if (*t == T_PART && plain_count == 255)
            plain_count = use_count;
    }
    if (plain_count == 255)
        plain_count = use_count;
}

/* The numbers along x, y and z, each once, and 6 * its number for each point. */
static void write_points(model_t *m, uint8_t shift, uint8_t alone)
{
    static uint8_t k, i, j, n, at, all, *count;
    static int16_t v, known[MOST_POINTS];
    uint8_t *points;
    int16_t half = shift ? 1 << (shift - 1) : 0;

    /* The numbers come first, and nobody knows yet how many they are: put the points after the most. */
    points = to + 3 + 2 * MOST_POINTS;
    m->numbers = to;
    all = 0;
    for (k = 0; k != 3; ++k) {
        count = to++;
        *count = 0;
        n = 0;
        for (i = 0; i != use_count; ++i) {
            v = (raw[used[i]][k] + half) >> shift;
            for (j = 0; j != n; ++j)
                if (known[j] == v)
                    break;
            at = all + j;
            if (j == n) {
                known[n++] = v;
                *to++ = (uint8_t)v;
                if (m->size == WIDE)
                    *to++ = (uint16_t)v >> 8;
                for (j = i; j != use_count; ++j)
                    if ((raw[used[j]][k] + half) >> shift == -v)
                        break;
                if (v && !alone && j != use_count) {    /* its opposite costs next to nothing */
                    known[n++] = -v;
                    *to++ = m->size == WIDE ? 0 : OPPOSITE;
                    if (m->size == WIDE)
                        *to++ = OPPOSITE;
                }
            }
            points[3 * i + k] = 6 * at;
            if (i < m->plain_count) {
                if (!k)
                    m->plain_x = n;
                if (k == 2)
                    m->plain_z = n;
            }
        }
        *count = n;
        all += n;
    }
    memmove(to, points, 3 * use_count);
    m->points = to;
    to += 3 * use_count;
}

/* The numbers of a wide model again, in 8 bits. */
static void write_far(model_t *m, int16_t most)
{
    static uint8_t k, n;
    static int16_t v;
    const uint8_t *from = m->numbers;

    for (m->far_size = 0; most >> m->far_size > 126; ++m->far_size)
        ;
    m->far_numbers = to;
    for (k = 0; k != 3; ++k) {
        n = *from++;
        *to++ = n;
        for (; n; --n, from += 2) {
            v = (int16_t)(from[0] | (uint16_t)from[1] << 8);
            if (from[1] == OPPOSITE)
                *to++ = OPPOSITE;
            else
                *to++ = (uint8_t)((v + (m->far_size ? 1 << (m->far_size - 1) : 0)) >> m->far_size);
        }
    }
}

static int32_t way[3];          /* where a face looks */
static int32_t inside[3];       /* the middle of its part, times the number of its points */

/* From three points of a face: its way out of the part, 127 long. Returns 1 when they are the wrong way round. */
static uint8_t face_way(const uint8_t *t, uint8_t n, uint8_t parts, int8_t *out)
{
    static uint8_t k, turned;
    static int16_t u[3], v[3];
    static uint32_t square, root, bit;
    const int16_t *a = raw[t[0]], *b = raw[t[1]], *c = raw[t[2]], *d = n > 3 ? raw[t[3]] : a;
    int32_t dot;

    for (k = 0; k != 3; ++k) {
        u[k] = c[k] - a[k];
        v[k] = d[k] - b[k];
    }
    way[0] = (int32_t)u[1] * v[2] - (int32_t)u[2] * v[1];
    way[1] = (int32_t)u[2] * v[0] - (int32_t)u[0] * v[2];
    way[2] = (int32_t)u[0] * v[1] - (int32_t)u[1] * v[0];
    while (way[0] > 255 || way[0] < -255 || way[1] > 255 || way[1] < -255 || way[2] > 255 || way[2] < -255)
        for (k = 0; k != 3; ++k)
            way[k] /= 2;
    dot = 0;
    for (k = 0; k != 3; ++k)
        dot += way[k] * (a[k] - inside[k] / parts);
    turned = dot > 0;
    square = way[0] * way[0] + way[1] * way[1] + way[2] * way[2];
    root = 0;
    for (bit = 256; bit; bit >>= 1)
        if ((root + bit) * (root + bit) <= square)
            root += bit;
    if (!root)
        root = 1;
    for (k = 0; k != 3; ++k)
        out[k] = (int8_t)(way[k] * (turned ? 127 : -127) / (int32_t)root);
    return turned;
}

/* The middle of the points of the part at t. Gives how many. */
static uint8_t part_middle(const uint8_t *t)
{
    static uint8_t i, k, n, count;

    inside[0] = inside[1] = inside[2] = 0;
    count = 0;
    for (; *t && *t != T_PART; t += n) {
        n = text_length(t);
        if (n == 1)
            continue;
        for (i = 2; i != n; ++i, ++count)
            for (k = 0; k != 3; ++k)
                inside[k] += raw[t[i]][k];
    }
    return count;
}

/* flat: its faces lie on the ground or the deck, and are seen from above. */
static void write_faces(model_t *m, const uint8_t *t, uint8_t flat)
{
    static uint8_t n, i, middle, body, turned, faces;
    static int8_t out[3];
    static int32_t body_inside[3];
    part_t *p = m->part;

    m->parts = 1;
    m->plain_faces = 0;
    faces = 0;
    middle = body = part_middle(t);
    memcpy(body_inside, inside, sizeof inside);
    p->faces = to;
    for (; *t; ) {
        if (*t == T_NEAR) {
            m->plain_faces = faces;
            ++t;
            continue;
        }
        if (*t == T_PART) {
            *to++ = 0;
            ++p;
            ++m->parts;
            memcpy(inside, body_inside, sizeof inside);
            turned = face_way(t + 1, 3, body, out);
            for (i = 0; i != 3; ++i)
                p->corner[i] = place[t[1 + (turned ? 2 - i : i)]];
            p->faces = to;
            t += 4;
            middle = part_middle(t);
            continue;
        }
        ++faces;
        n = *t & FACE_CORNERS;
        *to++ = t[0];
        *to++ = t[1];
        turned = 0;
        out[0] = out[1] = out[2] = 0;
        if (n > 2)
            turned = face_way(t + 2, n, middle, out);
        if (flat)
            turned = way[1] < 0;
        for (i = 0; i != 3; ++i)
            *to++ = (uint8_t)out[i];
        for (i = 0; i != n; ++i)
            *to++ = place[t[2 + (turned ? n - 1 - i : i)]];
        t += 2 + n;
    }
    *to++ = 0;
    if (!m->plain_faces)
        m->plain_faces = 255;
}

/* The lines of a building that grows, in the order of the original. Its points are 14 and up here. */
static void write_frame(model_t *m, uint16_t a, uint8_t lines)
{
    m->frame = to;
    for (; lines; --lines) {
        *to++ = FACE_PLAIN | FACE_LINE | FACE_BOTH | 2;
        *to++ = C_STEEL;
        *to++ = 0;
        *to++ = 0;
        *to++ = 0;
        *to++ = place[ORIG(a++) + 14];
        *to++ = place[ORIG(a++) + 14];
    }
    *to++ = 0;
}

static const uint16_t frames[4] = { FRAME_CENTRE, 0xCC9D + BASE_FRAME, 0xCB5A + BASE_FRAME, 0xCBD7 + BASE_FRAME };
static const uint8_t frame_lines[4] = { 24, 28, 26, 20 };

void models_read(void)
{
    static uint8_t n, i, k, shift, lines;
    static int16_t most, v;
    static uint32_t longest, d;
    const recipe_t *r = recipes;
    const uint8_t *numbers;
    model_t *m = models;
    uint16_t f;

    to = TABLES;
    for (n = 0; n != MODELS; ++n, ++r, ++m) {
        if (n == M_MANTA_2) {           /* the same as the player's, in other colours */
            memcpy(m, m - 1, sizeof *m);
            continue;
        }
        if (r->source == SMALL)
            small_points(r->record);
        else
            solid_points(r, n);
        if (r->source == MOUNTAIN)      /* its points count from the middle of the island */
            for (i = 10; i != 18; ++i) {
                raw[i][0] += 4 * 1403;
                raw[i][2] += 4 * 1403;
            }
        more_points(r->more);
        memset(place, 255, sizeof place);
        use_count = 0;
        find_used(r->text);
        m->count = use_count;
        m->plain_count = plain_count;
        lines = n >= M_CENTRE && n <= M_FACTORY ? frame_lines[n - M_CENTRE] : 0;
        f = lines ? frames[n - M_CENTRE] : 0;
        for (i = 0; i != 2 * lines; ++i)
            use(ORIG(f + i) + 14);
        m->frame_count = use_count;
        /* how large it is */
        most = 0;
        longest = 0;
        for (i = 0; i != use_count; ++i) {
            d = 0;
            for (k = 0; k != 3; ++k) {
                v = raw[used[i]][k];
                if (v < 0)
                    v = -v;
                if (v > most)
                    most = v;
                d += (uint32_t)v * (uint16_t)v;
            }
            if (d > longest)
                longest = d;
        }
        for (v = 0, k = 14; k--;)       /* the root */
            if ((uint32_t)(v + (1 << k)) * (uint16_t)(v + (1 << k)) <= longest)
                v += 1 << k;
        if (r->source == SMALL) {
            m->radius = (v >> 4) + 1;
            shift = 3;                  /* as many bits as fit in a signed byte */
            for (m->size = 0; shift && most >> shift < 127; ++m->size)
                --shift;
            ++shift;
        } else {
            m->radius = (v >> 2) + 1;
            m->size = WIDE;
            shift = 2;
        }
        write_points(m, shift, n == M_RUNWAY);
        m->far_numbers = m->numbers;
        m->far_size = 0;
        if (m->size == WIDE && n != M_RUNWAY)
            write_far(m, most >> 2);
        write_faces(m, r->text, r->source == PLATE || n == M_DECK_MARKS || n == M_DECK);
        if (lines)
            write_frame(m, f, lines);
        if (n == M_RUNWAY) {            /* the largest x is the end that grows */
            numbers = m->numbers + 1;
            while ((int8_t)numbers[1] < 8)
                numbers += 2;
            runway_end = TABLES + (numbers - TABLES);
        }
    }
}

void nearer_make(void)
{
    static int16_t d;

    for (d = -128; d != 128; ++d)
        TABLES[TABLE_NEARER + (uint8_t)d] = (uint8_t)(int16_t)((int32_t)d * 512 / (512 + d));
}

#ifndef HOST
/* The build stops when one of these is longer than its place. */
typedef char models_fit[TABLE_MODELS + MODELS * sizeof(model_t) <= TABLE_ACTORS ? 1 : -1];
typedef char asm_places[TABLE_READY == 0x0F38 && sizeof(ready_t) == 19 && sizeof(eye_t) == 46 && sizeof(node_t) == 14 && sizeof(model_t) == 39 && M_RUNWAY == 21 && sizeof(box_t) == 27 ? 1 : -1];   /* place.asm */
typedef char readies_fit[TABLE_READY + THINGS * sizeof(ready_t) <= TABLE_NEARER ? 1 : -1];
typedef char actors_fit[TABLE_ACTORS + THINGS * sizeof(actor_t) <= TABLE_EYE ? 1 : -1];
typedef char eye_fits[TABLE_EYE + sizeof(eye_t) <= TABLE_SINES ? 1 : -1];
typedef char deck_is_there[sizeof(node_t) * (MOST_NODES + 2) + 33 + MOST_NODES == 0x1C3 && sizeof(look_t) == 0x1C6 ? 1 : -1];     /* fill.asm */
typedef char look_fits[sizeof(look_t) <= 0x200 ? 1 : -1];
typedef char back_fits[0x300 + sizeof(back_t) <= 0x500 ? 1 : -1];

static void overs_make(void)
{
    static uint16_t n;
    uint16_t v;
    uint8_t *low = TABLES + OVERS;

    for (n = 0; n != 512; ++n, ++low) {
        v = n ? (uint16_t)(33554432UL / (512 + n)) : 65535U;
        low[0] = (uint8_t)v;
        low[512] = v >> 8;
    }
}

/* MMU2 and MMU3 have the pages of the view. */
void *start_make(void)
{
    ZXN_WRITE_MMU0(PAGE_ORIG_0);
    ZXN_WRITE_MMU1(PAGE_ORIG_0 + 1);
    memset(&eye, 0, sizeof eye);
    memset(actors, 0, THINGS * sizeof(actor_t));
    models_read();
    overs_make();
    memcpy(TABLES + TABLE_SINES, sine_table, 514);
    nearer_make();
    ZXN_WRITE_MMU0(255);
    ZXN_WRITE_MMU1(255);
    return 0;
}
#endif
