/* The chart: islands by owner and kind, the supply links, both carriers, the vehicles that are out with their
 * destinations. A unit of an island's place is 2^zoom pixels. facts.c has made the zoom and the middle. */
#include "pages/inside.h"

/* Bytes of an island. */
#define OWNER(i) ((i)[2] & 7)           /* 1 the player, 2 the enemy, 4 nobody */
#define KIND(i) ((i)[2] >> 5 & 3)       /* base, defence, resource, factory */
#define ACTIVE(i) ((i)[2] & 0x80)

static uint8_t zoom;
static int16_t here_x[32], here_y[32];  /* the islands, in the window */

/* Bank 6: the addresses of the line drawings of an island, for zoom 5, 6 and 7. */
#define MOUNTAINS 0xC49F
#define RUNWAYS 0xC4F9
#define CENTRES 0xC529
#define BUILDINGS 0xC54B
#define KIND_SHAPES 0xC579              /* by 4 * (zoom - 5) + kind */
/* Faces, as numbers of points. */
static const uint8_t mountain_face[] = { 8, 1, 2, 3, 4, 5, 6, 7, 8 };
static const uint8_t runway_face[] = { 6, 1, 2, 3, 4, 5, 6 };
static const uint8_t screen_out[] = { 4, 6, 7, 8, 9 }, screen_in[] = { 4, 1, 2, 3, 4 };
static const uint8_t screen_foot[] = { 4, 11, 12, 13, 14 };
static const uint8_t missile_face[] = { 13, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13 };
static const uint8_t factory_face[] = { 10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };

/* Signs of the kinds: 3 and 5 pixels wide, from bit 7 on. */
static const uint8_t signs_3[4][3] = {
    { 0xE0, 0xA0, 0xE0 }, { 0xE0, 0xE0, 0x40 }, { 0x40, 0x40, 0xE0 }, { 0xA0, 0xE0, 0xE0 }
};
static const uint8_t signs_5[4][5] = {
    { 0xF8, 0x88, 0xA8, 0x88, 0xF8 }, { 0xF8, 0xF8, 0x70, 0x70, 0x20 },
    { 0x20, 0x70, 0x50, 0xD8, 0x88 }, { 0x50, 0x50, 0xF8, 0xA8, 0xF8 }
};

/* How far the coast is from the edge of the square, top to bottom, in 16ths of half its size; and how much it
 * changes from island to island. */
static const uint8_t coast[17] = { 6, 3, 2, 1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 1, 2, 4, 7 };
static const uint8_t bays[8] = { 0, 1, 0, 2, 1, 0, 2, 0 };

static uint8_t owner_colour(uint8_t owner)
{
    return owner == 1 ? OWN : owner == 2 ? ENEMY : NEUTRAL;
}

/* An island's ground: 2 * half + 1 rows around a point. Shallow water, then sand with `sand`, then the land. */
static void land(int16_t x, int16_t y, uint8_t half, uint8_t n, uint8_t sand, uint8_t colour)
{
    static uint8_t left[69], right[69];
    uint8_t rows = half * 2, r, i, part, a, b;
    uint8_t rim = half < 6 ? 1 : 2, inner = !sand ? 0 : half > 20 ? 2 : 1;
    uint16_t step = (16 << 8) / (rows + 1), at = 0;
    int16_t wide = rows + 1, x0 = x - half, y0 = y - half;

    /* The coast between two of its points. */
    for (r = 0; r <= rows; r++, at += step) {
        i = (uint8_t)(at >> 8);
        part = (uint8_t)at >> 4;
        a = coast[i] + bays[(i + n) & 7];
        b = coast[i + 1] + bays[(i + 1 + n) & 7];
        left[r] = (uint8_t)((uint16_t)(uint8_t)((uint8_t)(a * (16 - part)) + (uint8_t)(b * part)) * half >> 8);
        a = coast[i] + bays[(i * 3 + n) & 7];
        b = coast[i + 1] + bays[(i * 3 + 3 + n) & 7];
        right[r] = (uint8_t)((uint16_t)(uint8_t)((uint8_t)(a * (16 - part)) + (uint8_t)(b * part)) * half >> 8);
    }
    rect(x0 + left[0], y0 - rim, wide - left[0] - right[0], rim, SHALLOW);
    rect(x0 + left[rows], y0 + rows + 1, wide - left[rows] - right[rows], rim, SHALLOW);
    for (r = 0; r <= rows; r++, y0++) {
        if (y0 < 0 || y0 > 95)
            continue;
        a = left[r];
        b = right[r];
        rect(x0 + a - rim, y0, wide - a - b + 2 * rim, 1, SHALLOW);
        if (sand)
            rect(x0 + a, y0, wide - a - b, 1, sand);
        if (r >= inner && r <= rows - inner)
            rect(x0 + a + inner, y0, wide - a - b - 2 * inner, 1, colour);
    }
}

static void sign(int16_t x, int16_t y, const uint8_t *rows, uint8_t n, uint8_t scale, uint8_t colour)
{
    uint8_t r, i, bit;

    if (scale == 1) {
        window_bits(W(x, y), n, n, rows, colour);
        return;
    }
    for (r = 0; r != n; r++, rows++, y += scale)
        for (i = 0, bit = 0x80; i != n; i++, bit >>= 1)
            if (*rows & bit)
                rect(x + i * scale, y, scale, scale, colour);
}

static void grid(void)
{
    static const uint8_t steps[8] = { 20, 20, 10, 5, 5, 2, 1, 1 };
    int16_t v, at;
    uint8_t step = steps[zoom];

    rect(96 - (100 << zoom) - MAP_X, 48 - (60 << zoom) + MAP_Y, (200 << zoom) + 1, (120 << zoom) + 1, SEA);
    for (v = -100; v <= 100; v += step) {
        at = 96 + (v << zoom) - (int16_t)MAP_X;
        if (at >= 0 && at < 192)
            rect(at, 48 - (60 << zoom) + MAP_Y, 1, (120 << zoom) + 1, (v + 100) % 40 ? GRID : GRID_MAIN);
    }
    for (v = -60; v <= 60; v += step) {
        at = 48 - (v << zoom) + (int16_t)MAP_Y;
        if (at >= 0 && at < 96)
            rect(96 - (100 << zoom) - MAP_X, at, (200 << zoom) + 1, 1, (v + 60) % 40 ? GRID : GRID_MAIN);
    }
}

static int8_t nibble(uint8_t b)
{
    return (int8_t)(b << 4) >> 4;
}

static void link(uint8_t from, int8_t way)
{
    const uint8_t *islands = AT(ISLANDS_AT);
    uint8_t to = (uint8_t)(from + way), a, b;

    if (!way || to > 31)
        return;
    a = OWNER(islands + 8 * from);
    b = OWNER(islands + 8 * to);
    window_line(W(here_x[from], here_y[from]), W(here_x[to], here_y[to]),
                a != b || a == 4 ? GRID_MAIN : a == 1 ? OWN_DARK : BAD_DARK);
}

/* A link back. Nothing when the other island has it as its link on: that one is drawn already. */
static void link_back(uint8_t from, uint8_t bits_4)
{
    int8_t way = nibble(bits_4);
    uint8_t there, on;

    if (way >= 0)
        return;
    there = U8(ISLANDS_AT + 7 + 8 * (uint8_t)(from + way));
    on = (uint8_t)-way;
    if ((there & 15) != on && there >> 4 != on)
        link(from, way);
}

static void links(void)
{
    const uint8_t *island = AT(ISLANDS_AT);
    uint8_t n;

    for (n = 0; n != 32; n++, island += 8) {
        link(n, nibble(island[7]));
        link(n, nibble(island[7] >> 4));
        link_back(n, island[6]);
        link_back(n, island[6] >> 4);
    }
}

/* A building: the drawing is a point, or a small square. */
static void drawing_read(uint16_t table, uint8_t n, int16_t x, int16_t y)
{
    orig_map(PAGE_ORIG_6);
    shape_read(PAGE_ORIG_6, *(const uint16_t *)ORIG(table + 2 * n), x, y);
}

static void house(uint16_t table, int16_t x, int16_t y, uint8_t colour)
{
    int16_t w, h;

    drawing_read(table, zoom - 5, x, y);
    x = point_x[1];
    y = point_y[1];
    if (zoom == 5) {
        rect(x - 1, y - 1, 3, 3, colour);
        return;
    }
    /* The first line goes down or up one side, the second one to the other side. */
    w = point_x[3] - x;
    h = point_y[3] - y;
    if (w < 0) {
        x += w;
        w = -w;
    }
    if (h < 0) {
        y += h;
        h = -h;
    }
    rect(x - 1, y - 1, w + 3, h + 3, BLACK);
    rect(x, y, w + 1, h + 1, colour);
}

static void details(const uint8_t *island, int16_t x, int16_t y)
{
    uint8_t z = zoom - 5, kind = KIND(island), scale = z + 1;

    if (VIEW == 1 && RESOURCE_MAP) {
        if (!ACTIVE(island))
            return;
        drawing_read(KIND_SHAPES, 4 * z + kind, x, y);
        if (kind == 0) {
            shape_face(screen_out, STEEL);
            shape_face(screen_in, GOOD_DARK);
            shape_face(screen_foot, STEEL_DARK);
        } else if (kind == 1)
            shape_face(missile_face, STEEL_LIGHT);
        else if (kind == 3)
            shape_face(factory_face, STEEL);
        shape_lines(WHITE);
        return;
    }
    if (island[2] & 0x08) {
        drawing_read(MOUNTAINS, z, x, y);
        shape_face(mountain_face, WARN_DARK);
        shape_part(1, 8, AMBER);
        if (z)
            shape_part(9, 12, SAND);
    }
    if (island[3] & 0x20 && island[5] & 0x80) {
        drawing_read(RUNWAYS, z, x, y);
        if (z)
            shape_face(runway_face, STEEL);
        shape_lines(STEEL_LIGHT);
    }
    if (island[3] & 0x80)
        house(CENTRES, x, y, WHITE);
    if (island[4] & 0x80)
        house(BUILDINGS, x, y, AMBER);
    if (ACTIVE(island))
        sign(x + (scale << 1), y + (scale << 1) + z, signs_5[kind], 5, z == 2 ? 3 : scale, PALE);
}

static void name(uint8_t n, int16_t x, int16_t y)
{
    uint8_t length = name_read(n), half = length >> 1;

    ink = WHITE;
    paper = CLEAR;
    if (zoom < 5) {
        ink = DIM;
        text_tiny(0, 0, W(x - 2 * length, y - (zoom == 4 ? 14 : 12)));
    } else if (zoom == 5) {
        half++;
        text_tiny(0, 0, W(x - 8 * (half >> 1) + (half & 1 ? 4 : 0), y - 14));
    } else if (zoom == 6)
        text_tall(0, 0, W(x - 8 * half, y - 24));
    else
        text_double(0, 0, W(x - 16 * half, y - 48));
}

static void islands(void)
{
    const uint8_t *island = AT(ISLANDS_AT);
    uint8_t n, colour, half;
    int16_t x, y;

    for (n = 0; n != 32; n++, island += 8) {
        x = here_x[n];
        y = here_y[n];
        half = zoom < 2 ? 2 : zoom == 2 ? 3 : zoom == 3 ? 5 : 6;
        if (zoom >= 5)
            half = zoom == 5 ? 9 : zoom == 6 ? 17 : 34;     /* the name is above it */
        if (x < -half - 40 || x > 231 + half || y < -half - 3 || y > 110 + half)
            continue;
        colour = owner_colour(OWNER(island));
        if (zoom < 2) {
            if (ACTIVE(island))
                sign(x - 1, y - 1, signs_3[KIND(island)], 3, 1, colour + 1);
            else
                rect(x, y - 1, 2, 2, colour + 1);
            continue;
        }
        land(x, y, half, n, zoom < 4 ? 0 : SAND, colour);
        if (zoom == 2) {
            if (ACTIVE(island))
                sign(x - 1, y - 1, signs_3[KIND(island)], 3, 1, WHITE);
        } else if (zoom < 5) {
            if (ACTIVE(island))
                sign(x - 2, y - 2, signs_5[KIND(island)], 5, 1, WHITE);
        } else
            details(island, x, y);
        if (zoom >= 3)
            name(n, x, y);
    }
}

/* --- what moves ------------------------------------------------------------ */

static int16_t place_x, place_y;

#ifdef HOST
/* A test sees the place of each mark (1) and of each of the player's machines (0). */
void (*host_sign)(uint8_t mark, int16_t x, int16_t y);
#define SIGN(mark) do { if (host_sign) host_sign(mark, place_x, place_y); } while (0)
#else
#define SIGN(mark)
#endif

/* A place of 24 bits: 256 units of the chart are one of the islands' places. */
static int16_t chart(const uint8_t *place)
{
    return (int16_t)(6 * (uint16_t)(place[1] | place[2] << 8) + ((uint16_t)(6 * place[0]) >> 8));
}

static void place(const uint8_t *x, const uint8_t *y)
{
    uint8_t back = 8 - zoom;

    place_x = 96 + (chart(x) >> back) - (int16_t)MAP_X;
    place_y = 48 - (chart(y) >> back) + (int16_t)MAP_Y;
}

/* As the original: a sign is there when its middle is in the window or a little outside. */
static uint8_t near_window(void)
{
    return place_x >= -4 && place_x <= 196 && place_y >= -4 && place_y <= 100;
}

/* Shapes: forward and to the right, of 8. */
static const int8_t ship_shape[] = { 5, 11, 0, 5, 4, -10, 4, -10, -4, 5, -4 };
static const int8_t manta_shape[] = { 4, 8, 0, -6, 7, -3, 0, -6, -7 };
static const int8_t walrus_shape[] = { 5, 7, 0, 3, 4, -6, 4, -6, -4, 3, -4 };

static void machine(const int8_t *shape, uint8_t heading, uint8_t colour, uint8_t edge)
{
    static const int8_t sizes[8] = { 3, 3, 4, 5, 5, 6, 8, 14 };
    uint8_t n = *shape++, i;
    int16_t s, c, f, r;

    orig_map(PAGE_ORIG_5);
    s = (int8_t)*ORIG(0x6D00 + heading);
    c = (int8_t)*ORIG(0x6D00 + (uint8_t)(heading + 64));
    for (i = 0; i != n; i++) {
        f = *shape++ * sizes[zoom];
        r = *shape++ * sizes[zoom];
        face_x[i] = place_x + ((f * s + r * c + 512) >> 10);
        face_y[i] = place_y - ((f * c - r * s + 512) >> 10);
    }
    face_fill(n, colour);
    face_edge(n, edge);
}

/* The mark of a destination, and the way to it from the last place. order 2: the computer steers there. */
static void destination(uint16_t order)
{
    const uint8_t *mark = AT(order + DESTINATIONS);
    int16_t x = place_x, y = place_y;

    if (!*mark)
        return;
    place(mark + 1, mark + 4);
    SIGN(1);
    window_line(W(x, y), W(place_x, place_y), U8(order) == 2 ? AMBER : STEEL);
    window_line(W(place_x - 2, place_y - 2), W(place_x + 2, place_y + 2), WHITE);
    window_line(W(place_x - 2, place_y + 2), W(place_x + 2, place_y - 2), WHITE);
}

static void carrier(uint8_t n, uint8_t colour, uint8_t edge)
{
    const uint8_t *thing = AT(THINGS_AT + 32 * n);

    if (!(thing[0] & 1))
        return;
    place(thing + 1, thing + 6);
    if (n == 1)
        SIGN(0);
    if (near_window())
        machine(ship_shape, thing[11], colour, edge);
}

static void units(void)
{
    uint8_t manta = VIEW == 4, i, state;
    const uint8_t *thing;

    for (i = 3; i--;) {
        state = U8((manta ? MANTA_STATES : WALRUS_STATES) + i);
        if (state != 0 && state != 2)
            continue;
        thing = AT(U16((manta ? MANTA_THINGS : WALRUS_THINGS) + 2 * i));
        place(thing + 1, thing + 6);
        destination((manta ? ORDER_MANTA : ORDER_WALRUS) + 7 * i);
        place(thing + 1, thing + 6);
        SIGN(0);
        if (near_window())
            machine(manta ? manta_shape : walrus_shape, thing[11], manta ? CYAN : GOOD, BLACK);
    }
}

void map_make(void)
{
    const uint8_t *island = AT(ISLANDS_AT);
    uint8_t n;

    zoom = MAP_ZOOM;
    for (n = 0; n != 32; n++, island += 8) {
        here_x[n] = 96 + ((int8_t)island[0] << zoom) - (int16_t)MAP_X;
        here_y[n] = 48 - ((int8_t)island[1] << zoom) + (int16_t)MAP_Y;
    }
    window_fill(BACK);
    grid();
    links();
    islands();
    /* The middle: what a click on PROG or the resource map takes. */
    rect(88, 48, 4, 1, EDGE);
    rect(101, 48, 4, 1, EDGE);
    rect(96, 40, 1, 4, EDGE);
    rect(96, 53, 1, 4, EDGE);
    if (VIEW == 1 && RESOURCE_MAP)
        return;
    if (PAGE == 6) {
        place(AT(CARRIER_AT + 1), AT(CARRIER_AT + 6));
        destination(ORDER_CARRIER);
    }
    if (VIEW >= 3)
        units();
    carrier(1, WHITE, BLACK);
}
