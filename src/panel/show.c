/* The picture of the panel. Each of the two Layer 2 pictures has a record of what it shows, and only what differs is
 * drawn. Every place is that of the original, from its own lists. */
#include <string.h>
#include "panel/panel.h"
#include "panel/inside.h"
#include "panel/pictures.h"
#include "draw/draw.h"
#include "game/pages.h"

/* Colours: tools/art/palette.py. */
#define LIT 8                   /* added to a colour of an icon */
#define METAL_DARK 208
#define METAL_LIGHT 212
#define SCREEN 214              /* the position box */
#define LETTERS 215
#define LABELS 217
#define GOOD 217
#define LOW 218
#define BAD 219
#define NIGHT 220               /* the ground of the gauges and of the status line */
#define SCORE 221
#define MARKS 222
#define HIGH_ABOVE 223
#define RED 10
#define YELLOW 14
#define WHITE 15

#ifdef HOST
#define ROW_AT(x, y) (host_picture[picture + 2 * ((y) >> 6)] + (((y) & 63) << 8 | (x)))
#else
#define ROW_AT(x, y) ((uint8_t *)(((uint16_t)((y) & 63) << 8) | (x)))
#endif

typedef struct {
    uint8_t x, y, columns, rows, icon;  /* icon 0: it has no light */
    uint8_t page;                       /* 0: no picture */
    uint16_t offset;
} button_t;

#define BUTTONS 12
static button_t buttons[BUTTONS];       /* the boxes of the page */
static uint8_t buttons_count, buttons_page;
static button_t column[10];             /* icons 8 to 17 */
static uint8_t column_view;

typedef struct {
    uint8_t change, page, view, lights[9];
    uint8_t island, blank, stock, radar;
    uint16_t message;
    int8_t gauge[7];
    int16_t x, y;
    uint16_t heading;
} shown_t;

static shown_t shown[3];
static shown_t *old;

/* Puts a value in the record. 1: it was another one.
 * WORKAROUND(z88dk or-byte-tests-stale-hl): the plain form is `if (old->x == y) return; old->x = y;` in each place. After
 * the test the compiler takes HL for the address of old->x, but it is that of y, so y is stored in itself. */
static uint8_t renew(uint8_t *seen, uint8_t now)
{
    if (*seen == now)
        return 0;
    *seen = now;
    return 1;
}
static uint8_t renew16(uint16_t *seen, uint16_t now)
{
    if (*seen == now)
        return 0;
    *seen = now;
    return 1;
}
#define NO_GAUGE 127

/* --- icons ------------------------------------------------------------- */

/* The finished picture of an icon, by the address of the original's. */
static void picture_find(button_t *b, uint16_t at)
{
    const picture_t *p;
    static uint8_t left;

    orig_map(PAGE_PICTURES);
    p = PICTURES;
    if (at < 0x8000) {
        at -= 0x4000;
        p += PICS_ICONS;
        left = PICS_ICONS_COUNT;
    } else {
        at -= 0x8000;
        p += PICS_ICONS2;
        left = PICS_ICONS2_COUNT;
    }
    b->page = 0;
    for (; left; --left, ++p)
        if (p->from == at) {
            b->page = p->page;
            b->offset = p->offset;
            return;
        }
}

static void rim(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    box(x - 1, y - 1, w + 2, 1, 0);
    box(x - 1, y, 1, h, 0);
    box(x - 1, y + h, w + 2, 1, METAL_LIGHT);
    box(x + w, y, 1, h, METAL_LIGHT);
    box(x - 1, y + h + 1, w + 2, 1, METAL_DARK);
}

/* The number on the picture of a vehicle or a drone, from the original's three digits. */
static void number_put(const button_t *b, uint8_t light)
{
    static uint8_t n;

    n = b->icon;
    if (PAGE == 11)
        n -= 45;
    if (!n || n > 3 || VIEW < 2)
        return;
    orig_map(PAGE_ORIG_5);
    bits(b->x + 8, b->y + 1, 1, 5, ORIG(0x72F0 - 5 + 5 * n), light ? YELLOW : 183, CLEAR);
}

static void button_put(const button_t *b)
{
    const uint8_t *from;
    uint8_t *to;
    static uint8_t y, w, h, x, light;

    if (!b->page)
        return;
    light = b->icon && is_lit(b->icon) ? LIT : 0;
    orig_map(b->page);
    from = PICTURE_AT(b->offset);
    w = b->columns << 3;
    y = b->y;
    third_map(y >> 6);
    for (h = b->rows << 3; h; --h, ++y) {
        if (!(y & 63))
            third_map(y >> 6);
        to = ROW_AT(b->x, y);
        x = w;
        do {
            *to++ = *from++ | light;
        } while (--x);
    }
    number_put(b, light);
}

static void columns_find(void)
{
    static uint8_t i;
    uint16_t at;
    button_t *b = column;

    for (i = 0; i != 10; ++i, ++b) {
        if (i < 5) {
            b->x = 8;
            b->y = 8 + 24 * i;
            orig_map(PAGE_ORIG_5);
            at = *(const uint16_t *)ORIG(0x65C0 + 2 * i);
        } else {
            b->x = 232;
            b->y = 24 * i - 112;
            orig_map(PAGE_ORIG_2);
            at = *(const uint16_t *)ORIG(0x914A + 10 * VIEW + 2 * (i - 5));
        }
        b->columns = b->rows = 2;
        b->icon = 8 + i;
        picture_find(b, at);
    }
    column_view = VIEW;
}

/* --- the bottom part --------------------------------------------------- */

#define PLACE(b) (((b)->y & 0x38) << 2 | (b)->x >> 3)   /* its first cell, from row 16 */

/* The boxes of the page, once for both pictures. */
static void buttons_find(void)
{
    const uint8_t *p;
    button_t *b;
    static uint8_t i, n;
    static uint16_t at, pictures[BUTTONS];

    buttons_page = page_new;
    buttons_count = 0;
    if (PAGE < 5)
        return;
    at = icon_boxes();
    p = ORIG(at);
    n = *p++;
    b = buttons;
    for (i = 0; i != n; ++i, ++b, p += 6) {
        b->x = p[0];
        b->y = p[1] + 128;
        b->columns = p[2];
        b->rows = p[3] & 127;
        pictures[i] = p[3] & 128 ? 0 : *(const uint16_t *)(p + 4);
    }
    list_map(CLICK_LIST);
    for (i = 0, b = buttons; i != n; ++i, ++b)
        b->icon = cell_icon(PLACE(b));
    for (i = 0, b = buttons; i != n; ++i, ++b) {
        b->page = 0;
        if (pictures[i])
            picture_find(b, pictures[i]);
    }
    buttons_count = n;
}

/* The words beside the gauges: the original's bitmaps of 8 pixels a line. */
typedef struct {
    uint16_t at;
    uint8_t lines, y;
} word_t;
static const word_t word_depth = { 0x82BB, 29, 141 }, word_temperature = { 0x7E03, 23, 144 }, word_speed = { 0x6ACF, 29, 141 },
    word_height = { 0x6AEF, 17, 147 }, word_fuel = { 0x7E1D, 23, 144 };

/* The marks of a gauge in one column of cells, and its word. */
static void scale_put(uint8_t cell, const word_t *w)
{
    static uint8_t x, y;

    x = cell << 3;
    for (y = 139; y != 171; y += 8) {
        box(x + 6, y, 2, 1, MARKS);
        box(x + 7, y + 4, 1, 1, MARKS);
    }
    box(x + 5, 171, 3, 1, MARKS);
    list_map(w->at);
    bits(x, w->y, 1, w->lines, ORIG(w->at), WHITE, CLEAR);
}

static void instruments_put(void)
{
    const uint8_t *p;
    static uint8_t left, i;
    static uint8_t places[3][4];
    uint8_t *b = places[0];
    uint16_t at = instruments();

    if (!at)
        return;
    p = ORIG(at);
    left = *p++;
    for (i = 0; i != left; ++i, p += 6)
        memcpy(places[i], p, 4);
    for (; left; --left, b += 4) {
        /* x 24 is the radar, x 96 the position box */
        if (b[0] != 24)
            box(b[0], b[1] + 128, b[2] << 3, (b[3] & 127) << 3, b[0] == 96 ? SCREEN : NIGHT);
        rim(b[0], b[1] + 128, b[2] << 3, (b[3] & 127) << 3);
    }
    switch (PAGE) {
    case 5:
        scale_put(22, &word_depth);
        scale_put(24, &word_fuel);
        scale_put(26, &word_speed);
        break;
    case 10:
        scale_put(26, &word_temperature);
        break;
    case 20:
        scale_put(22, &word_height);
        /* and as page 15 */
    case 15:
        scale_put(24, &word_fuel);
        scale_put(26, &word_speed);
        break;
    case 21:
        scale_put(25, &word_height);
        /* and as pages 6 and 16 */
    case 6:
    case 16:
        scale_put(27, &word_speed);
        break;
    }
}

/* The words of the position box: a count, then x, y and a text each. The last one is the name, which is ours to print. */
static void position_words(void)
{
    static uint8_t left, x, y;
    static uint16_t at;

    ink = LABELS;
    paper = SCREEN;
    at = 0xB6CD;
    for (left = 4; left; --left) {
        orig_map(PAGE_ORIG_2);
        x = ORIG(at)[0];
        y = ORIG(at)[1];
        text(PAGE_ORIG_2, at + 2, x, y);
        at = text_next;
    }
}

static void tank_words(void)
{
    static uint8_t x;

    ink = WHITE;
    paper = NIGHT;
    text(PAGE_ORIG_2, VIEW == 3 ? 0xAD34 : 0xAD32, 145, 162);
    for (x = 152; x != 220; x += 4)
        box(x, 168, 1, 2, MARKS);
}

static void bottom_put(void)
{
    static uint8_t i;
    const button_t *b;

    console_put(2);
    if (buttons_page != page_new)
        buttons_find();
    for (i = buttons_count, b = buttons; i; --i, ++b) {
        rim(b->x, b->y, b->columns << 3, b->rows << 3);
        if (b->page)
            button_put(b);
        else if (PAGE != 5)
            box(b->x, b->y, b->columns << 3, b->rows << 3, NIGHT);      /* the tank */
    }
    instruments_put();
    if (PAGE >= 5 && !SUB_PAGE)
        position_words();
    if (PAGE == 17 || PAGE == 22)
        tank_words();
    /* no value is there yet */
    old->blank = 255;
    old->island = 255;
    old->stock = 255;
    memset(old->gauge, NO_GAUGE, sizeof old->gauge);
}

/* --- gauges ------------------------------------------------------------ */

static const uint8_t gauge_cells[7] = { 27, 25, 27, 23, 23, 26, 28 };

static uint8_t clamped(int8_t v)
{
    if (v < 0)
        return 0;
    return v > 32 ? 32 : v;
}

/* Speeds have a sign: -8 to 24. */
static int8_t signed_value(int8_t v)
{
    if (v > 24)
        return 24;
    return v < -8 ? -8 : v;
}

/* Is the gauge one with its zero above the foot? */
static uint8_t has_sign(uint8_t gauge)
{
    return (gauge == 0 || gauge == 6) && VIEW != 4;
}

static int8_t gauge_value(uint8_t gauge)
{
    const thing_t *t = (const thing_t *)AT(LIVE);

    if (!VEHICLE_LIVE && SUB_PAGE != 1)
        return -128;                                    /* empty */
    switch (gauge) {
    case 0:
        if (VIEW == 4)
            return clamped(t->speed >> 2);
        return signed_value(VIEW == 3 ? t->speed : (int8_t)(t->speed + 1) >> 1);
    case 1:
        if (PAGE != 5)
            return t->fuel >> 3;
        return CARRIER_FUEL > 63 ? 31 : CARRIER_FUEL >> 1;
    case 2:
        return clamped(LASER_HEAT);
    case 3:
        return clamped(ISLAND_DISTANCE);
    case 4:
        return clamped((int8_t)((uint16_t)t->height >> 6));
    case 5:
        return clamped((int8_t)(MANTA_HEIGHT_ORDER(MAP_MANTA) >> 6));
    }
    if (VIEW == 4)
        return clamped((int8_t)MANTA_SPEED_ORDER(MAP_MANTA) >> 2);
    return signed_value(VIEW == 3 ? (int8_t)WALRUS_SPEED_ORDER(MAP_WALRUS) : (int8_t)(CARRIER_SPEED_ORDER + 1) >> 1);
}

static uint8_t gauge_colour(uint8_t gauge, int8_t v)
{
    switch (gauge) {
    case 1:
        return v < 5 ? BAD : v < 12 ? LOW : GOOD;
    case 2:
        return v > 23 ? BAD : v > 12 ? LOW : GOOD;
    case 3:
    case 4:
        return HIGH_ABOVE;
    case 5:
    case 6:
        return LOW;                                     /* an order, not what is */
    }
    return v < 0 ? LOW : GOOD;
}

static void gauge_put(uint8_t gauge, int8_t v)
{
    static uint8_t x, top, lines;

    x = (gauge_cells[gauge] << 3) + 2;
    if (v == -128)
        lines = 0;
    else if (!has_sign(gauge)) {
        lines = v;
        top = 172 - v;
    } else if (v < 0) {
        lines = 1 - v;
        top = 163;
    } else {
        lines = v + 1;
        top = 163 - v;
    }
    box(x, 139, 4, 33, 0);
    if (lines)
        box(x, top, 4, lines, gauge_colour(gauge, v));
}

static void gauges_put(void)
{
    static uint8_t i, bit;
    int8_t v;

    if (SUB_PAGE > 1)
        return;
    for (i = 0, bit = 1; i != 7; ++i, bit <<= 1) {
        if (!(GAUGES & bit))
            continue;
        v = gauge_value(i);
        if (renew((uint8_t *)old->gauge + i, v))
            gauge_put(i, v);
    }
}

/* The stock of fuel for the vehicles: 99 is 63 pixels. */
static void tank_put(void)
{
    static uint8_t stock, half, length;

    stock = VIEW == 3 ? WALRUS_FUEL : MANTA_FUEL;
    if (!renew(&old->stock, stock))
        return;
    half = stock >> 1;
    length = half + (half >> 2) + (half >> 4) - (half >> 5);
    box(152, 171, 64, 3, 0);
    if (length)
        box(152, 171, length, 3, stock < 10 ? BAD : stock < 25 ? LOW : GOOD);
}

/* --- the position box -------------------------------------------------- */

/* Each part is rounded down, as in the original. */
uint16_t degrees(uint16_t heading) FASTCALL
{
    uint32_t v = (uint32_t)heading + (heading >> 2) + (heading >> 3) + (heading >> 5);

    return (uint16_t)(v >> 8);
}

static char digits[7];

static void coordinate_put(int16_t v, uint8_t x)
{
    static const uint16_t tens[4] = { 10000, 1000, 100, 10 };
    static uint8_t i, n;
    uint16_t size = v < 0 ? -v : v;

    digits[0] = v < 0 ? '-' : '+';      /* over the digit of the ten thousands: a fault of the original */
    for (i = 0; i != 4; ++i) {
        for (n = '0'; size >= tens[i]; size -= tens[i])
            ++n;
        if (i)
            digits[i] = n;
    }
    digits[4] = '0' + (uint8_t)size;
    digits[5] = 0;
    text_own(digits, x, 144);
}

static void heading_put(uint16_t h)
{
    static uint16_t v;
    static uint8_t n;

    v = degrees(h);
    for (n = '0'; v >= 100; v -= 100)
        ++n;
    digits[0] = n;
    for (n = '0'; v >= 10; v -= 10)
        ++n;
    digits[1] = n;
    digits[2] = '0' + (uint8_t)v;
    digits[3] = 0;
    text_own(digits, 98, 157);
}

static void position_put(void)
{
    static uint8_t all;

    ink = LETTERS;
    paper = SCREEN;
    all = renew(&old->blank, readout_blank);
    if (all && readout_blank) {
        box(98, 144, 30, 5, SCREEN);
        box(134, 144, 30, 5, SCREEN);
        box(98, 157, 18, 5, SCREEN);
    }
    if (!readout_blank) {
        if (renew16((uint16_t *)&old->x, readout_x) | all) {
            coordinate_put(readout_x, 98);
        }
        if (renew16((uint16_t *)&old->y, readout_y) | all) {
            coordinate_put(readout_y, 134);
        }
        if (renew16(&old->heading, readout_heading) | all) {
            heading_put(readout_heading);
        }
    }
    if (renew(&old->island, NEAR_ISLAND)) {
        box(98, 170, 60, 5, SCREEN);
        digits[0] = (char)(0xE0 | NEAR_ISLAND);         /* the code of its name */
        digits[1] = 0;
        ink = YELLOW;
        text_own(digits, 98, 170);
    }
}

/* --- the status line --------------------------------------------------- */

static void status_put(void)
{
    uint16_t at = MESSAGE;

    if (!renew16(&old->message, (uint16_t)message_new << 8 | GAME_ENDS))
        return;
    box(32, 120, 192, 8, NIGHT);
    if (!at)
        return;
    paper = NIGHT;
    ink = GAME_ENDS ? RED : LOW;
    if (at == SCORE_TEXT) {
        ink = SCORE;
        text_own((const char *)AT(SCORE_TEXT), 34, 122);
    } else
        text(at < 0xC000 ? PAGE_ORIG_2 : PAGE_ORIG_4, at, 34, 122);
}

/* --- all --------------------------------------------------------------- */

static void lights_put(void)
{
    static uint8_t i, n, bit, differs;
    const button_t *b;

    for (i = 0; i != 9; ++i) {
        differs = old->lights[i] ^ lights[i];
        if (!differs)
            continue;
        old->lights[i] = lights[i];
        n = i << 3;
        for (bit = 0; bit != 8; ++bit, ++n, differs >>= 1) {
            if (!(differs & 1))
                continue;
            if (n >= 8 && n < 18) {
                button_put(column + n - 8);
                continue;
            }
            for (b = buttons; b != buttons + buttons_count; ++b)
                if (b->icon == n)
                    button_put(b);
        }
    }
}

void panel_forget(void)
{
    shown[0].change = shown[1].change = shown[2].change = panel_change - 1;
    shown[0].view = shown[1].view = shown[2].view = 255;
}

void panel_show(void)
{
    static uint8_t i;

    old = shown;
    if (picture != PICTURE_A)
        old += picture == PICTURE_B ? 1 : 2;
    if (!renew(&old->change, panel_change))
        return;
    if (old->view == 255) {
        console_put(0);
        console_put(1);
        old->page = page_new - 1;
        old->message = (uint16_t)message_new << 8 | 255;        /* no value of GAME_ENDS */
        column_view = 255;
    }
    if (VIEW < 5 && renew(&old->view, VIEW)) {
        if (column_view != VIEW)
            columns_find();
        for (i = 0; i != 10; ++i)
            button_put(column + i);
        old->lights[1] = lights[1];
        old->lights[2] = (old->lights[2] & 0xFC) | (lights[2] & 3);
    }
    if (renew(&old->page, page_new)) {
        bottom_put();
        memcpy(old->lights, lights, sizeof old->lights);
        old->radar = radar_new - 1;
    }
    lights_put();
    status_put();
    if (PAGE < 5)
        return;
    gauges_put();
    if (!SUB_PAGE)
        position_put();
    if (PAGE == 5 && renew(&old->radar, radar_new))
        radar_put();
    if (PAGE == 17 || PAGE == 22)
        tank_put();
}
