#ifndef HOST                    /* page fill has its own copy of these: back.asm */
#define scale back_scale
#define along back_along
#define sine16 back_sine16
#define ratio back_ratio
#endif
#include "picture.h"

/* The sky and the sea: bands of colour along the horizon, and the crests of the waves. */

#define EDGES 29
#define HORIZON_EDGE 15
/* Rows below the horizon where a band ends, from the top of the sky down. */
static const int8_t edges[EDGES] = { -128, -112, -98, -85, -73, -62, -52, -43, -35, -28, -21, -15, -10, -6, -3, 0,
    2, 4, 7, 11, 16, 22, 29, 37, 46, 56, 67, 80, 96 };
#define STEEP 182               /* the least sine of a roll that is not taken as level: 0.6 degrees */

/* The bands from the left when the sea is on the left, and when the sky is: the edges with the sign that they have
 * along the row, and the colours. back_start makes them. */
static int8_t sea_edges[EDGES], sky_edges[EDGES];
static uint8_t sea_first[EDGES + 1], sky_first[EDGES + 1];

void *back_start(void)
{
    static uint8_t i;
    static int16_t d;
    uint8_t *t = tones;

    i = 0;
    for (d = -TONE_MIDDLE; d != 256; ++d) {
        while (i != EDGES && d >= edges[i])
            ++i;
        *t++ = i <= HORIZON_EDGE ? C_SKY + i : C_SEA + i - HORIZON_EDGE - 1;
    }
    for (i = 0; i != EDGES + 1; ++i) {
        sky_first[i] = i <= HORIZON_EDGE ? C_SKY + i : C_SEA + i - HORIZON_EDGE - 1;
        sea_first[EDGES - i] = sky_first[i];
    }
    for (i = 0; i != EDGES; ++i) {
        sky_edges[i] = edges[i];
        sea_edges[EDGES - 1 - i] = edges[i] == -128 ? 127 : -edges[i];
    }
    return 0;
}

static void bands_tilted(int16_t s, int16_t c, int16_t horizon)
{
    static int32_t v;
    static int16_t over;
    back_t *b = back;

    v = (((int32_t)c * -(ROWS - 1)) >> 7) - ((int32_t)horizon << 8);
    v = (v << 14) / s + ((int32_t)MIDDLE_X << 8);
    b->from = (int16_t)(v >> 8);
    b->from_part = (uint8_t)v;
    v = ((int32_t)c << 8) / s;
    b->step = (int16_t)(v >> 8);
    b->step_part = (uint8_t)v;
    over = (int16_t)(2097152L / (s < 0 ? -s : s));
    band_offsets(s > 0 ? sea_edges : sky_edges, over, EDGES);
    b->colours = s > 0 ? sea_first : sky_first;
    b->band_count = EDGES;
}

static int16_t roll_s, roll_c;

/* Rows of crests lie across the way of the eye, `space` apart on the sea, and stay where they are while
 * the eye passes over them. Along a row they are 64 pixels apart, each row with its own start, and
 * a turn moves them all to the side. */
static void crests_make(int16_t horizon, int16_t height, uint16_t pitch, uint16_t head)
{
    static uint16_t way, space;
    static uint8_t step;
    static int16_t away, s, c;

    space = 32;
    step = 1;
    while (space < (uint16_t)height && space != 4096) {
        space <<= 1;
        step <<= 1;
    }
    way = eye.way_a + along(eye.way_b - eye.way_a);
    crest_step = step;
    crest_row = way >> 5 & ~(step - 1);
    away = space - (way & (space - 1));
    if (!pitch)                 /* the first rows are below the picture */
        while (away < 5 * height) {
            away += space;
            crest_row += step;
        }
    crest_y = height;
    crest_z = away;
    crest_dy = 0;
    crest_dz = space;
    if (pitch) {
        while (space < 1024) {  /* only what one is to the other counts: large numbers are more exact */
            space <<= 1;
            height <<= 1;
            away <<= 1;
        }
        s = sine16(pitch);
        c = sine16(pitch + 16384);
        crest_y = scale(height, c) - scale(away, s);
        crest_z = scale(away, c) + scale(height, s);
        crest_dy = -scale(space, s);
        crest_dz = scale(space, c);
    }
    crest_turn = (uint8_t)((uint16_t)(((uint32_t)head * 25) >> 10) << eye.sky_zoom);
    crest_zoom = eye.sky_zoom;
    crest_horizon = horizon;
    crest_rows = look.node_count < CREST_ROWS - CREST_ROWS_LEAST ? CREST_ROWS - look.node_count : CREST_ROWS_LEAST;
    crest_roll_s = roll_s;
    crest_roll_c = roll_c;
    crests_put();
}

void *back_make(void)
{
    static uint16_t roll;
    static int16_t horizon, height, moved;
    back_t *b = back;

    roll = eye.sky_roll;
    horizon = eye.sky_horizon;
    height = eye.sky_height;

    roll_s = roll ? sine16(roll) : 0;
    roll_c = roll ? sine16(roll + 16384) : 16384;
    b->crest_count = 0;
    b->kind = roll_s < STEEP && roll_s > -STEEP ? BACK_LEVEL : BACK_BANDS;
    if (b->kind == BACK_LEVEL && roll_c < 0) {
        b->kind = BACK_BANDS;
        roll_s = STEEP;
    }
    if (b->kind == BACK_LEVEL) {
        roll_s = 0;
        b->tone = TONE_MIDDLE - ROWS / 2 - horizon;
    } else {
        bands_tilted(roll_s, roll_c, horizon);
        /* The strip is as wide as the view and what the bands move in all rows. */
        if (b->step < 19 && b->step > -19) {
            moved = (int16_t)(((int32_t)b->step * 256 + b->step_part) * (ROWS - 1) >> 8);
            b->strip_most = b->from + (moved > 0 ? moved + 1 : 0);
            b->strip_length = RIGHT + 1 - LEFT + 2 + (moved < 0 ? -moved : moved);
            b->kind = BACK_STRIP;
        }
    }
    if (height > 0)
        crests_make(horizon, height, eye.sky_pitch, eye.sky_head);
    return 0;
}
