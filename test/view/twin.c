/* What points.asm and fill.asm do, in C for the computer: the same results in every bit. */
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "picture.h"

uint8_t table_page[8192] __attribute__((aligned(2))), work_page[8192] __attribute__((aligned(2)));
int16_t thing_at[3];
static int16_t sum_in[3];
uint8_t rough_set, rough_head, rough_pitch, rough_roll;
uint8_t ways_x = 255, ways_z = 255;
uint8_t scale_by, point_count, number_size, tint, tint_plain, face_colour, face_shown, face_most;
const uint8_t *number_at, *point_at, *face_at;
int8_t sun[3];

int16_t scale(int16_t a, int16_t b)
{
    int s = a * b < 0 ? -1 : 1;
    assert(b >= -16384 && b <= 16384);
    return (int16_t)(s * ((s * a * b + 8192) >> 14));
}

int16_t along(int16_t d) { return (int16_t)((d * view_part) >> 8); }

int16_t sine16(uint16_t a)
{
    int from = sine_table[a >> 8], d = sine_table[(a >> 8) + 1] - from;
    return (int16_t)(from + d * (a & 255) / 256);
}

void turn_make(int16_t *m, uint16_t head, uint16_t pitch, uint16_t roll)
{
    static int16_t s, c, sp, cp, sr, cr, a, b;

    s = sine16(head);
    c = sine16(head + 16384);
    if (!(pitch | roll)) {
        m[0] = m[8] = c;
        m[2] = -s;
        m[6] = s;
        m[4] = 16384;
        m[1] = m[3] = m[5] = m[7] = 0;
        return;
    }
    sp = sine16(pitch);
    cp = sine16(pitch + 16384);
    sr = sine16(roll);
    cr = sine16(roll + 16384);
    a = -scale(sp, s);          /* y after the pitch: a, cp, b */
    b = -scale(sp, c);
    m[6] = scale(cp, s);
    m[7] = sp;
    m[8] = scale(cp, c);
    m[0] = scale(cr, c) - scale(sr, a);
    m[1] = -scale(sr, cp);
    m[2] = -scale(cr, s) - scale(sr, b);
    m[3] = scale(cr, a) + scale(sr, c);
    m[4] = scale(cr, cp);
    m[5] = scale(cr, b) - scale(sr, s);
}


static int16_t sum_3(const int16_t *m) { return (int16_t)(scale(sum_in[0], m[0]) + scale(sum_in[1], m[1]) + scale(sum_in[2], m[2])); }

void eye_times(void)
{
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        int v = 0;
        for (int k = 0; k < 3; k++) v += scale(eye_m[3 * i + k], own_m[3 * j + k]);
        thing_m[3 * i + j] = (int16_t)v;
    }
}

void eye_times_head(void) { eye_times(); }

void light_make(void)
{
    for (int i = 0; i < 3; i++) sun[i] = (int8_t)(((own_m[3 * i] >> 8) * LIGHT_X + (own_m[3 * i + 1] >> 8) * LIGHT_Y + (own_m[3 * i + 2] >> 8) * LIGHT_Z) >> 6);
}

static int part64(int a, int b) { return (int8_t)((a * b) >> 6); }

void turn_rough(void)
{
#define SIN(a) (sine_table[(uint8_t)(a)] >> 8)
    int s = SIN(rough_head), c = SIN(rough_head + 64), sp = SIN(rough_pitch), cp = SIN(rough_pitch + 64), sr = SIN(rough_roll), cr = SIN(rough_roll + 64);
    int a = -part64(sp, s), b = -part64(sp, c);
    int m[9] = { part64(cr, c) - part64(sr, a), -part64(sr, cp), -(part64(cr, s) + part64(sr, b)), part64(cr, a) + part64(sr, c), part64(cr, cp), part64(cr, b) - part64(sr, s), part64(cp, s), sp, part64(cp, c) };
    for (int i = 0; i < 9; i++) own_m[i] = (int16_t)((m[i] * 256) | (own_m[i] & 255));
}

void eye_times_rough(void)
{
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        int v = 0;
        for (int k = 0; k < 3; k++) v += (eye_m[3 * i + k] >> 8) * (own_m[3 * j + k] >> 8);
        thing_m[3 * i + j] = (int16_t)(v * 4);
    }
}

const ready_t *place_ready;
node_t *place_node;

static int beside(int v, int w, int r) { return abs(v) - r > w + (r >> 3); }

void order_put(int16_t key)
{
    int i = look.node_count;
    for (; i && look.nodes[look.order[i - 1]].key < key; i--) look.order[i] = look.order[i - 1];
    look.order[i] = look.node_count++;
}

void ready_make(ready_t *r)
{
    int most = 0, s = 0;
    for (int k = 0; k < 3; k++) {
        int a = r->actor->a[k], b = r->actor->b[k];
        r->way[2 * k] = (int16_t)a;
        r->way[2 * k + 1] = (int16_t)(b - a);
        most |= a < 0 ? ~a : a;
        most |= b < 0 ? ~b : b;
    }
    if (most < 8192) for (int v = most + r->round; v < 8192 && s < 6; v <<= 1) s++;
    r->scale = (uint8_t)s;
    r->round = (int16_t)(r->round << s);
    for (int k = 0; k < 6; k++) r->way[k] = (int16_t)(r->way[k] << s);
}

uint8_t place_make(void)
{
    const ready_t *p = place_ready;
    node_t *n = place_node;
    int s = p->scale, r = p->round, x, y;
    for (int k = 0; k < 3; k++) sum_in[k] = (int16_t)(p->way[2 * k] + along(p->way[2 * k + 1]));
    int deep_at = (int16_t)(sum_3(eye_m + 6) + (look.from_ship_z >> (6 - s))), z = deep_at;
    if ((int16_t)(z + r) < 0) return 0;
    if (z < 0) z = 0;
    z = z >> zoom >> 2;
    int w = z + (z >> 1);
    x = (int16_t)(sum_3(eye_m) + (look.from_ship_x >> (6 - s)));
    if (beside(x, w, r)) return 0;
    y = sum_3(eye_m + 3);
    if (beside(y, w >> 1, r)) return 0;
    n->scale = (uint8_t)s;
    n->at[0] = (int16_t)x;
    n->at[1] = (int16_t)y;
    n->at[2] = (int16_t)deep_at;
    n->key = (int16_t)(deep_at >> s);
    n->depth = n->key >> zoom;
    return 1;
}

/* The key of a small thing after the boxes near it. */
static int16_t boxed_key(const ready_t *r, int16_t key)
{
    static uint8_t front, behind;
    static int16_t from;
    const int16_t *k = box_keys;

    front = r->front;
    behind = r->behind;
    if (!look.plate_seen) {
        front &= ship_boxes;
        behind &= ship_boxes;
    }
    for (; front | behind; front >>= 1, behind >>= 1, ++k) {
        if (!((front | behind) & 1))
            continue;
        from = key - *k;
        if ((uint16_t)(from + BOX_REACH) > 2 * BOX_REACH)
            continue;
        if (front & 1) {
            if (from >= 0)
                key = *k - 1;
        } else if (from <= 0)
            key = *k + 1;
    }
    return key;
}

static void small_put(void)
{
    node_t *n = look.nodes + look.node_count;

    if (look.node_count == MOST_NODES)
        return;
    if (!place_make() || n->key <= SMALL_MIDDLE)
        return;
    n->key = boxed_key(place_ready, n->key);
    n->model = place_ready->actor->type;
    n->actor = place_ready->actor;
    order_put(n->key);
}

void smalls_put(void)
{
    place_ready = readies;
    for (int i = eye.ready_count; i; i--, place_ready++)
        if (place_ready->actor->type > 7) { place_node = look.nodes + look.node_count; small_put(); }
}

static int16_t box_x, box_z;

static void box_turn(const int16_t *p)
{
    int16_t x = (int16_t)(scale(box_x, p[1]) - scale(box_z, p[0]));
    box_z = (int16_t)(scale(box_x, p[0]) + scale(box_z, p[1]));
    box_x = x;
}

static int16_t side_v, side_eye;

static uint8_t side_of(const int16_t *p)
{
    return side_v > p[1] ? side_eye > p[1] ? 1 : 2 : side_v < p[0] ? side_eye < p[0] ? 1 : 2 : 0;
}

#define FRONT 1
#define BEHIND 2

/* Which boxes hide a small thing, and which it hides: a plane between the two says so. */
void sides_find(ready_t *r)
{
    static uint8_t i, where, turned, mate, bit;
    static int16_t dx, dz, x, z, height, eye_x, eye_z;
    const actor_t *a = r->actor;
    box_t *b = boxes;

    r->front = r->behind = 0;
    height = eye.height_b - a->b[1];
    mate = 0;                   /* this box is at the place of the one before: x to eye_z may be there already */
    for (i = box_count, bit = 1; i; --i, ++b, bit <<= 1) {
        if (!mate)
            turned = 0;
        mate = b->mate;
        dx = a->b[0] - b->x;
        dz = a->b[2] - b->z;
        if ((uint16_t)(dx + 1300) > 2600 || (uint16_t)(dz + 1300) > 2600)
            continue;
        side_v = height;
        side_eye = eye.height_b;
        where = side_of(&b->size.low);
        if (!(where & FRONT)) {
            if (!turned) {
                turned = 1;
                if (!b->ready) {
                    b->ready = 1;
                    box_x = -behind_x - b->x;
                    box_z = -behind_z - b->z;
                    box_turn(&b->s);
                    b->eye_x = box_x;
                    b->eye_z = box_z;
                }
                eye_x = b->eye_x;
                eye_z = b->eye_z;
                box_x = dx;
                box_z = dz;
                box_turn(&b->s);
                x = box_x;
                z = box_z;
            }
            side_v = x;
            side_eye = eye_x;
            where |= side_of(&b->size.left);
            if (!(where & FRONT)) {
                side_v = z;
                side_eye = eye_z;
                where |= side_of(&b->size.aft);
            }
        }
        if (where & FRONT)
            r->front |= bit;
        else if (where || b->size.hollow)
            r->behind |= bit;
    }
}

int16_t land_round, land_x[3], land_z[3];

uint8_t land_make(uint8_t where)
{
    node_t *n = place_node;
    int s = look.plate.scale, most = 0, r = land_round << s, at[3];
    for (int k = 0; k < 3; k++) {
        int v = where == 0 ? land_x[k] : where == 1 ? land_z[k] - land_x[k] : -land_x[k] - land_z[k];
        at[k] = (int16_t)(look.plate.at[k] + (v >> (2 - s)));
        most |= abs(at[k]);
    }
    n->key = (int16_t)(at[2] >> s);
    if (at[2] + r < 0) return 0;
    int w = (at[2] < 0 ? 0 : at[2]) >> zoom >> 2;
    w += w >> 1;
    if (beside(at[0], w, r) || beside(at[1], w >> 1, r)) return 0;
    if (most < 8192) for (most += r; most < 8192 && s != 6; s++) { most <<= 1; for (int k = 0; k < 3; k++) at[k] *= 2; }
    for (int k = 0; k < 3; k++) n->at[k] = (int16_t)at[k];
    n->scale = (uint8_t)s;
    n->depth = n->key >> zoom;
    return 1;
}

int16_t ratio(int16_t v, int16_t z);
int16_t node_x, node_y;

void node_ratios(int16_t z)
{
    node_x = ratio(node.at[0], z);
    node_y = ratio(node.at[1], z);
}

#define PIECE 33
static uint8_t piece_cut;       /* a part of it is not in the picture: its places have 16 bits */

static uint8_t *place_put(uint8_t *to, int16_t x, int16_t y)
{
    *to++ = (uint8_t)x;
    if (piece_cut)
        *to++ = (uint16_t)x >> 8;
    *to++ = (uint8_t)y;
    if (piece_cut)
        *to++ = (uint16_t)y >> 8;
    return to;
}

uint8_t piece_put(void)
{
    static int16_t x, y;
    static int8_t r, ax, ay, bx, by;
    static uint8_t p, q;
    const actor_t *a = node.actor;
    uint8_t *to = list_end;
    int16_t z;

    if (node.depth < 7 * PIECE)
        return 0;
    z = node.at[2] >> zoom;
    x = ratio(node.at[0], z);
    y = ratio(node.at[1], z);
    r = (int8_t)ratio(PIECE << node.scale, z);
    if (x > 95 + r || x < -96 - r || y > 47 + r || y < -48 - r)
        return 1;
    piece_cut = x > 95 - r || x < r - 96 || y > 47 - r || y < r - 48;
    p = a->pitch_a + (uint8_t)(along((int16_t)((uint16_t)(uint8_t)(a->pitch_b - a->pitch_a) << 8)) >> 8);
    q = a->roll_a + (uint8_t)(along((int16_t)((uint16_t)(uint8_t)(a->roll_b - a->roll_a) << 8)) >> 8);
    ax = (int8_t)(((int16_t)r * (int8_t)(sine16((uint16_t)(p + 64) << 8) >> 8)) >> 6);
    ay = (int8_t)(((int16_t)r * (int8_t)(sine16((uint16_t)p << 8) >> 8)) >> 6);
    q = (uint8_t)(sine16((uint16_t)(q & 127) << 8) >> 9) + 12;  /* how much of its width shows, of 64 */
    bx = -(int8_t)(((int16_t)ay * (int8_t)q) >> 6);
    by = (int8_t)(((int16_t)ax * (int8_t)q) >> 6);
    x += MIDDLE_X;
    y += MIDDLE_Y;
    *to++ = piece_cut ? 4 : ITEM_SMALL | 4;
    *to++ = C_FIRE + tint_plain;
    to = place_put(to, x + ax, y + ay);
    to = place_put(to, x + bx, y + by);
    to = place_put(to, x - ax, y - ay);
    to = place_put(to, x - bx, y - by);
    if (!piece_cut)
        to = place_put(to, x + ax, y + ay);
    list_end = to;
    return 1;
}

void ways_make(void)
{
    const uint8_t *p = number_at;
    int16_t *to = ways, was[3] = { 0, 0, 0 };
    int down = number_size == WIDE ? 0 : 6 + number_size - scale_by;
    assert(down >= 0);
    for (int axis = 0; axis < 3; axis++)
        for (int n = *p++; n; n--, to += 3) {
            assert(to < ways + 126);
            int wide = number_size == WIDE, v = wide ? (int16_t)(p[0] | p[1] << 8) : (int8_t)p[0], back_way = wide ? p[1] == OPPOSITE : p[0] == OPPOSITE;
            p += 1 + wide;
            for (int k = 0; k < 3; k++) {
                int m = way_m[3 * k + axis], w;
                if (back_way) w = -was[k];
                else if (wide) w = scale((int16_t)m, (int16_t)(v << scale_by));
                else w = (m >> down) * v / 256;
                was[k] = (int16_t)w;
                to[k] = (int16_t)(axis == 1 ? w + thing_at[k] : w);
            }
        }
}

static int divide_by(int v, int z, int more, int *wild)
{
    int e = 0, m = z, x = abs(v), h = x >> 8, l = x & 255;
    while (m < 512) m <<= 1, e--;
    while (m > 1023) m >>= 1, e++;
    int over = table_page[OVERS + m - 512] | table_page[OVERS + m] << 8, shift = e + 1 + more;
    long r = ((long)(h * (over >> 8)) << 8) + h * (over & 255) + l * (over >> 8);
    if (shift >= 1) { r = (r >> 8) >> (shift - 1); r = (r >> 1) + (r & 1); }
    else if (!shift) r = (r >> 8) + (r >> 7 & 1);
    else r = r << -shift >> 8;
    if (r > 0x1FFF) r = 0x1FFF, *wild = 1;
    return v < 0 ? -(int)r : (int)r;
}

static int divide(int v, int z, int *wild) { return divide_by(v, z, 0, wild); }

int16_t crest_y, crest_z, crest_dy, crest_dz, crest_horizon, crest_roll_s, crest_roll_c;
uint16_t crest_row;
uint8_t crest_rows, crest_step, crest_turn, crest_zoom, codes_any, codes_all;

int16_t ratio(int16_t v, int16_t z) { int wild; return (int16_t)divide(v, z, &wild); }

void band_offsets(const int8_t *edges, int16_t over, uint8_t n)
{
    for (int i = 0; i < n; i++) back->offsets[i] = (int16_t)((edges[i] * over) >> 7);
}

static void crest_put(int x, int y, int n, int colour)
{
    if (x < LEFT || x > RIGHT || y < TOP || y > BOTTOM || back->crest_count == MOST_CRESTS) return;
    if (n > RIGHT + 1 - x) n = RIGHT + 1 - x;
    back->crests[back->crest_count++] = (crest_t){ (uint8_t)x, (uint8_t)y, (uint8_t)n, (uint8_t)colour };
}

void crests_put(void)
{
    for (int k = 0; k < crest_rows; k++, crest_y += crest_dy, crest_z += crest_dz) {
        int wild, y;
        crest_row += crest_step;
        if (crest_z >= 32000) break;
        if (crest_z < 16) continue;
        y = (int16_t)(divide(crest_y, crest_z, &wild) << crest_zoom);
        int below = y - crest_horizon;
        if (below < 4) break;
        int colour = below > 255 ? 0 : tones[TONE_MIDDLE + below] - 3, length = below > 48 ? 8 : 2 + below / 8, start = (crest_row * 37 + (crest_row >> 3) - crest_turn) & 63;
        if (colour < C_SEA) colour = C_SEA;
        if (!crest_roll_s) {
            if (y >= -48 && y < 48) for (int i = 0; i < 3; i++) crest_put(LEFT + start + 64 * i, MIDDLE_Y + y, length, colour);
            continue;
        }
        if (y < -120 || y > 120) continue;
        int x = start - 128, s = crest_roll_s >> 8, c = crest_roll_c >> 8, x1 = x * c - y * s, y1 = y * c + x * s;
        for (int i = 0; i < 5; i++, x1 += crest_roll_c >> 2, y1 += crest_roll_s >> 2) crest_put(MIDDLE_X + (x1 >> 6), MIDDLE_Y + (y1 >> 6), length, colour);
    }
}

void way_scale(int16_t over, uint8_t n) { for (int i = 0; i < n; i++) way_m[i] = scale(thing_m[i], over); }

/* 2^(14 + 11 + n) / z, at most 16384 */
static int16_t over_make(int16_t z, uint8_t n)
{
    int e = 0, m = z;
    while (m < 512) m <<= 1, e--;
    while (m > 1023) m >>= 1, e++;
    assert(e - (int8_t)n >= 2);
    return (int16_t)((table_page[OVERS + m - 512] | table_page[OVERS + m] << 8) >> (e - (int8_t)n));
}

static void codes_of(int i, int x, int y, int more)
{
    uint8_t *c = corners + 8 * i;
    c[0] = (x < LEFT ? CODE_LEFT : x > RIGHT ? CODE_RIGHT : 0) | (y < TOP ? CODE_ABOVE : y > BOTTOM ? CODE_BELOW : 0) | more;
    c[1] = x; c[2] = x >> 8; c[3] = y; c[4] = y >> 8;
    codes_any |= c[0]; codes_all &= c[0];
}

static int nearer(int v, int g)
{
    int t = abs(v) * abs(g) >> 9;
    return v - ((v < 0) != (g < 0) ? -t : t);
}

void points_middle(void)
{
    const uint8_t *p = point_at;
    codes_any = 0; codes_all = 0x7F;
    for (int i = 0; i < point_count; i++, p += 3) {
        int v[3];
        for (int k = 0; k < 3; k++) v[k] = (int16_t)(ways[p[0] / 2 + k] + ways[p[1] / 2 + k] + ways[p[2] / 2 + k]);
        int d = (v[2] + 32) >> 6, g = (int8_t)table_page[TABLE_NEARER + (uint8_t)d];
        assert(d >= -128 && d < 128);
        codes_of(i, (nearer(v[0], g) + 128 * 128 + 64) >> 7, (nearer(v[1], g) + 64 * 128 + 64) >> 7, 0);
        assert((int16_t)(corners[8 * i + 1] | corners[8 * i + 2] << 8) > -120 && (int16_t)(corners[8 * i + 1] | corners[8 * i + 2] << 8) < 376);
    }
}

void points_flat(void)
{
    codes_any = codes_all = 0;
    const uint8_t *p = point_at;
    for (int i = 0; i < point_count; i++, p += 3) {
        uint8_t *c = corners + 8 * i;
        c[0] = c[2] = c[4] = 0;
        for (int k = 0; k < 2; k++) c[1 + 2 * k] = (uint16_t)(ways[p[0] / 2 + k] + ways[p[1] / 2 + k] + ways[p[2] / 2 + k]) >> 8;
    }
}

void points_make(void)
{
    const uint8_t *p = point_at;
    codes_any = 0; codes_all = 0x7F;
    for (int i = 0; i < point_count; i++, p += 3) {
        uint8_t *c = corners + 8 * i;
        int16_t *d = deep + 4 * i;
        for (int k = 0; k < 3; k++) d[k] = (int16_t)(ways[p[0] / 2 + k] + ways[p[1] / 2 + k] + ways[p[2] / 2 + k]);
        d[2] >>= zoom;
        if (d[2] < near_z) { c[0] = CODE_NEAR | CODE_CUT; codes_any |= c[0]; codes_all &= c[0]; continue; }
        int wild = 0, x = MIDDLE_X + divide(d[0], d[2], &wild), y = MIDDLE_Y + divide(d[1], d[2], &wild);
        codes_of(i, x, y, wild ? CODE_CUT : 0);
    }
}

uint8_t part_near(const uint8_t *p)
{
#define X(i) (int16_t)(corners[p[i] + 1] | corners[p[i] + 2] << 8)
#define Y(i) (int16_t)(corners[p[i] + 3] | corners[p[i] + 4] << 8)
    return (long)(X(1) - X(0)) * (Y(2) - Y(1)) > (long)(Y(1) - Y(0)) * (X(2) - X(1));
}

uint16_t node_head, node_pitch, node_roll;

void node_angles(const actor_t *a)
{
    node_head = (uint16_t)(a->head_a + along((int16_t)(a->head_b - a->head_a)));
    node_pitch = a->flies ? (uint16_t)((a->pitch_a << 8) + along((int16_t)((a->pitch_b - a->pitch_a) << 8))) : 0;
    node_roll = a->flies ? (uint16_t)((a->roll_a << 8) + along((int16_t)((a->roll_b - a->roll_a) << 8))) : 0;
    rough_head = node_head >> 8; rough_pitch = node_pitch >> 8; rough_roll = node_roll >> 8;
}

static uint8_t is_flat;
void model_points(uint8_t count)
{
    static int16_t z, x, y, over;
    static uint16_t times;
    static uint8_t i;
    const model_t *m = node_model;

    number_at = m->numbers;
    number_size = m->size;
    point_at = m->points;
    point_count = count;
    times = node.depth < 0 ? 0 : node.depth;    /* its middle can be behind the eye */
    if (times >= 5 * node_radius && times >= (uint16_t)1024 << m->far_size && m != models + M_RUNWAY) {
        z = node.at[2] >> zoom;
        node_ratios(z);
        x = node_x;
        y = node_y;
        is_flat = 1;
        /* It reaches 256 / 14 or 256 / 8 pixels from its middle. points_flat has no test of the sides of the picture, so
         * all of it must be inside. */
        i = busy ? 34 : 20;
        if (times < (busy ? node_radius << 3 : 14 * node_radius) || x > 95 - i || x < i - 96 || y > 47 - i || y < i - 48)
            is_flat = 2;
        over = over_make(z, node.scale + m->far_size - is_flat);
        way_scale(over, is_flat == 1 ? 6 : 9);
        if (m->size == WIDE)
            number_size = SMALLEST;
        number_at = m->far_numbers;
        scale_by = 6;
        if (is_flat == 1) {
            way_m[6] = way_m[7] = way_m[8] = 0;
            thing_at[0] = (MIDDLE_X + x) << 8 | 0x80;
            thing_at[1] = (MIDDLE_Y + y) << 8 | 0x80;
            ways_make();
            points_flat();
            return;
        }
        thing_at[0] = x << 7;
        thing_at[1] = y << 7;
        thing_at[2] = 0;
        ways_make();
        points_middle();
        return;
    }
    is_flat = 0;
    memcpy(way_m, thing_m, sizeof way_m);
    thing_at[0] = node.at[0];
    thing_at[1] = node.at[1];
    thing_at[2] = node.at[2];
    scale_by = node.scale;
    ways_make();
    points_make();
}

static int at(int i, int k) { return (int16_t)(corners[i + k] | corners[i + k + 1] << 8); }

static int part_of(int b, int f, int k, int share)
{
    int from = deep[b / 2 + k], way = (int16_t)(deep[f / 2 + k] - from);
    return (int16_t)(from + scale((int16_t)way, (int16_t)share));
}

uint8_t cut_near(void)
{
    int n = cut_head & 15, count = 0, wild = 0;
    int16_t out[12][2];
    for (int i = 0, last = cut_at[n - 1]; i < n; last = cut_at[i++]) {
        int this = cut_at[i];
        if ((corners[last] ^ corners[this]) & CODE_NEAR) {
            int b = corners[this] & CODE_NEAR ? this : last, f = b == this ? last : this;
            int den = (int16_t)(deep[f / 2 + 2] - deep[b / 2 + 2]), num = (int16_t)(near_z - deep[b / 2 + 2]), unused = 0;
            int share = 2 * divide_by(num, den, -5, &unused), z = part_of(b, f, 2, share), x = part_of(b, f, 0, share), y = part_of(b, f, 1, share);
            y = MIDDLE_Y + divide(y, z, &wild);
            x = MIDDLE_X + divide(x, z, &wild);
            if (wild) return 0;
            out[count][0] = (int16_t)x; out[count++][1] = (int16_t)y;
        }
        if (!(corners[this] & CODE_NEAR)) {
            if (corners[this] & CODE_CUT) return 0;
            out[count][0] = (int16_t)at(this, 1); out[count++][1] = (int16_t)at(this, 3);
        }
    }
    if (count < 3) return 1;
    if (!(cut_head & FACE_ON)) {
        int d = count > 3 ? 3 : 0;
        if ((long)(out[2][0] - out[0][0]) * (out[d][1] - out[1][1]) - (long)(out[2][1] - out[0][1]) * (out[d][0] - out[1][0]) <= 0) return 1;
    }
    *list_end++ = (uint8_t)count; *list_end++ = face_colour;
    memcpy(list_end, out, 4 * count);
    list_end += 4 * count;
    face_shown = 1;
    return 1;
}

void faces_make(void)
{
    if (codes_all & 0x7F) return;
    const uint8_t *f = face_at;
    for (int h; face_most && (h = *f); f += 5 + (h & 15), face_most--) {
        int n = h & 15, all = 0xFF, any = 0;
        const uint8_t *c = f + 5;
        if (h & FACE_ON && !face_shown) continue;
        if (!(h & FACE_ON)) face_shown = 0;
        for (int i = 0; i < n; i++) all &= corners[c[i]], any |= corners[c[i]];
        if (all & ~CODE_CUT) continue;
        face_colour = f[1] + (h & FACE_PLAIN ? tint_plain : tint);
        if (!(h & FACE_PLAIN)) {
            int s = ((int8_t)f[2] * sun[0] + (int8_t)f[3] * sun[1] + (int8_t)f[4] * sun[2] + 14336) >> 12;
            face_colour += s < 0 ? 0 : s > 7 ? 7 : s;
        }
        if (h & FACE_LINE ? any : any & CODE_CUT) {
            uint8_t keep = face_shown;
            cut_at = c; cut_head = h;
            if (h & (FACE_LINE | FACE_BOTH) || !cut_near()) face_cut();
            if (h & FACE_ON) face_shown = keep;
            continue;
        }
        int back_way = 0;
        if (n > 2 && !(h & FACE_ON)) {
            int p = c[0], q = c[1], r = c[2], s = c[3 % n];
            back_way = (long)(at(r, 1) - at(p, 1)) * (at(s, 3) - at(q, 3)) - (long)(at(r, 3) - at(p, 3)) * (at(s, 1) - at(q, 1)) <= 0;
            if (back_way && !(h & FACE_BOTH)) continue;
        }
        uint8_t turned[16];
        if (back_way) { for (int i = 0; i < n; i++) turned[i] = c[n - 1 - i]; c = turned; }
        face_shown = 1;
        uint8_t *to = list_end;
        *to++ = h & FACE_LINE ? ITEM_LINE | 2 : any ? n : n | ITEM_SMALL;
        *to++ = face_colour;
        for (int i = 0; i < n; i++)
            if (any) { memcpy(to, corners + c[i] + 1, 4); to += 4; }
            else { *to++ = corners[c[i] + 1]; *to++ = corners[c[i] + 3]; }
        if (!any && !(h & FACE_LINE)) { *to++ = corners[c[0] + 1]; *to++ = corners[c[0] + 3]; }
        list_end = to;
    }
}

/* --- fill.asm --- */

uint8_t screen[128 * 256];

static void put(int x, int y, uint8_t c)
{
    assert(x >= LEFT && x <= RIGHT && y >= TOP && y <= BOTTOM);
    if (y >= fill_first) screen[y * 256 + x] = c;
}

static void run(int x0, int x1, int y, uint8_t c) { for (int x = x0; x <= x1; x++) put(x, y, c); }

static void line(const uint8_t *p, uint8_t c)
{
    int x = p[0], y = p[1], dx = abs(p[2] - x), dy = abs(p[3] - y), sx = p[2] < x ? -1 : 1, sy = p[3] < y ? -1 : 1, far = dx > dy ? dx : dy, near = dx > dy ? dy : dx, e = far >> 1;
    for (int n = far; ; n--) {
        put(x, y, c);
        if (c == C_SHOT && y < BOTTOM) put(x, y + 1, c);
        if (!n) break;
        e -= near;
        if (e < 0) { e += far; x += sx; y += sy; }
        else if (dx > dy) x += sx; else y += sy;
    }
}

static int small_step(int d, int rows)
{
    int r = 65536 / rows, a = abs(d);
    if (rows == 1) r = 65535;
    int s = a * (r >> 8) + (a * (r & 255) >> 8);
    return d < 0 ? -s : s;
}

static void polygon(const uint8_t *p, int small, int n, uint8_t c)
{
    static int left[128], right[128];
    int top = 999, low = -999, xs[16], ys[16], most_x = -9999, least_x = 9999;
    for (int i = 0; i < n; i++) {
        xs[i] = small ? p[2 * i] : (int16_t)(p[4 * i] | p[4 * i + 1] << 8);
        ys[i] = small ? p[2 * i + 1] : (int16_t)(p[4 * i + 2] | p[4 * i + 3] << 8);
        if (ys[i] < top) top = ys[i];
        if (ys[i] > low) low = ys[i];
        if (xs[i] < least_x) least_x = xs[i];
        if (xs[i] > most_x) most_x = xs[i];
    }
    if (top == low) {
        if (top < TOP || top > BOTTOM || !small) return;
        run(least_x, most_x, top, c);
        return;
    }
    for (int i = 0; i < 128; i++) left[i] = 999, right[i] = -999;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n, x0 = xs[i], y0 = ys[i], x1 = xs[j], y1 = ys[j], *side = right;
        if (y0 == y1) continue;
        if (y0 > y1) { int t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; side = left; }
        if (small || (((x0 | x1) & ~255) == 0 && y0 >= TOP && y1 <= BOTTOM)) {
            int s = small_step(x1 - x0, y1 - y0), x = x0 * 256 + 128;
            for (int y = y0; y < y1; y++, x += s) side[y] = x >> 8;
            side[y1] = x1;
        } else {
            long q = y1 - y0 < 256 ? labs((long)x1 - x0) * (y1 - y0 == 1 ? 65535 : 65536 / (y1 - y0)) >> 8 : 256L * labs((long)x1 - x0) / (y1 - y0), s = x1 < x0 ? -q : q, x = x0 * 256L + 128;
            int y = y0;
            if (y < TOP) { x += s * (TOP - y); y = TOP; }
            for (; y <= y1 && y <= BOTTOM; y++, x += s) side[y] = (int)(x >> 8);
        }
    }
    if (top < TOP) top = TOP;
    if (low > BOTTOM) low = BOTTOM;
    for (int y = top; y <= low; y++) {
        int a = left[y] < LEFT ? LEFT : left[y], b = right[y] > RIGHT ? RIGHT : right[y];
        run(a, b, y, c);
    }
}

void *fill_make(void)
{
    const back_t *b = back;
    if (b->kind == BACK_LEVEL)
        for (int y = 0; y < ROWS; y++) run(LEFT, RIGHT, TOP + y, tones[b->tone + y]);
    else {
        long x = b->from * 256L + b->from_part;
        for (int y = 0; y < ROWS; y++, x += b->step * 256L + b->step_part) {
            int from = LEFT;
            for (int i = 0; i < b->band_count; i++) {
                int e = (int16_t)((x >> 8) + b->offsets[i]);
                if (e <= from) continue;
                if (e > RIGHT) { run(from, RIGHT, TOP + y, b->colours[i]); from = RIGHT + 1; break; }
                run(from, e - 1, TOP + y, b->colours[i]);
                from = e;
            }
            if (from <= RIGHT) run(from, RIGHT, TOP + y, b->colours[b->band_count]);
        }
    }
    for (int i = 0; i < b->crest_count; i++) run(b->crests[i].x, b->crests[i].x + b->crests[i].length - 1, b->crests[i].y, b->crests[i].colour);
    fill_first = 0;
    return fill_over();
}

void *fill_over(void)
{
    for (const uint8_t *p = list_first; *p;) {
        int n = *p & 15, kind = *p & 0xC0; uint8_t c = p[1];
        p += 2;
        if (kind == ITEM_SQUARE) { for (int y = 0; y < p[2]; y++) run(p[0], p[0] + p[2] - 1, p[1] + y, c); p += 3; }
        else if (kind == ITEM_LINE) { line(p, c); p += 4; }
        else { polygon(p, kind == ITEM_SMALL, n, c); p += kind ? 2 * n + 2 : 4 * n; }
    }
    return 0;
}
