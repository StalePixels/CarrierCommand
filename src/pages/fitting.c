/* The fitting page of a Walrus or a Manta. */
#include "pages/inside.h"

/* What a weapon is: its name and its text in bank 2, its drawing in bank 6. The Walrus has the first eight. */
#define NAMES 0xDFFC                    /* tables of addresses in bank 6 */
#define DRAWINGS 0xDFE4
static uint16_t text_at(uint16_t table, uint8_t n)
{
    orig_map(PAGE_ORIG_6);
    return *(const uint16_t *)ORIG(table + 2 * n);
}

/* A vehicle that is not in the bay: launching (a Walrus), repair, out, destroyed, launching (a Manta). */
#define STATES 0xDDC6                   /* bank 6: the addresses of the texts */

/* Faces: a colour, how many corners, their points. 0 ends a list. */
static const uint8_t walrus_faces[] = {
    STEEL_DARK, 6, 12, 13, 14, 15, 16, 17,
    STEEL, 4, 1, 2, 3, 4,
    STEEL_LIGHT, 3, 1, 6, 2,
    EDGE, 3, 6, 8, 7,
    STEEL_DARK, 3, 7, 8, 3, 0
};
static const uint8_t manta_faces[] = {
    STEEL, 3, 1, 2, 7,
    STEEL, 3, 12, 3, 4,
    STEEL_DARK, 4, 8, 11, 12, 7,
    STEEL_LIGHT, 4, 2, 9, 10, 3, 0
};
static const uint8_t avatar_faces[] = {
    STEEL, 6, 4, 5, 6, 7, 16, 17,
    STEEL, 4, 17, 18, 1, 4,
    STEEL_LIGHT, 4, 7, 8, 15, 16,
    EDGE, 6, 9, 10, 11, 12, 13, 14,
    BAD, 4, 1, 2, 3, 4, 0
};
static const uint8_t virus_faces[] = {
    STEEL, 6, 1, 2, 3, 4, 5, 6,
    BAD_DARK, 6, 8, 9, 10, 11, 12, 13, 0
};
static const uint8_t pod_faces[] = {
    STEEL, 8, 1, 2, 3, 4, 5, 6, 7, 8,
    STEEL_DARK, 3, 10, 11, 12,
    STEEL_DARK, 3, 13, 14, 15, 0
};
static const uint8_t one_missile[] = { STEEL_LIGHT, 13, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0 };
static const uint8_t two_missiles[] = {
    STEEL, 13, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
    STEEL_LIGHT, 13, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 0
};
static const uint8_t three_missiles[] = {
    STEEL, 13, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
    STEEL, 13, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
    STEEL_LIGHT, 13, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 0
};
static const uint8_t quasar_faces[] = {
    STEEL_LIGHT, 4, 1, 2, 3, 4,
    STEEL_LIGHT, 4, 5, 6, 7, 8,
    STEEL, 6, 9, 10, 11, 12, 13, 14, 0
};
static const uint8_t quaker_faces[] = { STEEL, 8, 1, 2, 3, 4, 5, 6, 7, 8, 0 };
static const uint8_t *const weapon_faces[12] = {
    avatar_faces, virus_faces, pod_faces, pod_faces, pod_faces, one_missile, two_missiles, three_missiles,
    quasar_faces, quaker_faces, one_missile, three_missiles
};

static uint8_t weapon;                  /* 0 to 11 */

static void solid(uint16_t at, const uint8_t *face, uint8_t colour)
{
    shape_read(PAGE_ORIG_6, at, 0, 0);
    for (; *face; face += face[1] + 2)
        shape_face(face + 1, *face);
    shape_lines(colour);
}

/* A picture of 16x16 pixels of bank 5: four of 8x8, left to right and down. The low byte goes round. */
static void icon(uint16_t at, uint8_t x, uint8_t y, uint8_t colour, uint8_t ground)
{
    uint8_t i, low = (uint8_t)at;

    orig_map(PAGE_ORIG_5);
    for (i = 0; i != 4; i++, low += 8)
        bits(P(x + (i & 1 ? 8 : 0), y + (i & 2 ? 8 : 0)), 1, 8, ORIG((at & 0xFF00) | low), colour, ground);
}

static void button(uint16_t at, uint8_t x, uint8_t y, uint8_t colour, uint8_t ground, uint8_t edge)
{
    frame(P(x - 1, y - 1), 18, 18, edge);
    icon(at, x, y, colour, ground);
}

/* Laser, bomb or pod, missile. n is the vehicle's own number of the weapon. */
static uint16_t weapon_icon(uint8_t n)
{
    if (!n)
        return 0x7100;
    return n < (VIEW == 4 ? 2 : 5) ? 0x73A0 : 0x6F40;
}

/* A number with up to two zeros in front left out, and `after` it. */
static char *digits(char *s, uint8_t n, const char *after)
{
    if (n >= 100)
        *s++ = '0' + n / 100;
    if (n >= 10)
        *s++ = '0' + n / 10 % 10;
    *s++ = '0' + n % 10;
    while ((*s = *after++) != 0)
        s++;
    return s;
}

static void fuel(uint8_t level)
{
    static const uint8_t low[2] = { 8, 16 };
    uint8_t i, colour = level < low[0] ? BAD : level < low[1] ? WARN : GOOD;

    box(P(111, 15), 18, 37, PANEL);
    frame(P(111, 15), 18, 37, EDGE);
    orig_map(PAGE_ORIG_5);
    bits(P(112, 22), 1, 23, ORIG(0x7E1D), PALE, PANEL);
    for (i = 0; i != 9; i++)
        box(P(117, 17 + 4 * i), 3, 1, DIM);
    box(P(122, 17), 4, 33, BLACK);
    if (level > 33)
        level = 33;
    if (level)
        box(P(122, 50 - level), 4, level, colour);
}

static void place(uint8_t code, uint8_t x, uint8_t y)
{
    box(P(x - 1, y - 1), 18, 18, EDGE);
    if (code == 0xFF)
        box(P(x, y), 16, 16, WARN_DARK);
    else
        button(weapon_icon(code), x, y, WHITE, SELECT, WHITE);
}

void fitting_make(void)
{
    static char number[8];
    uint8_t walrus = VIEW == 3;
    uint8_t unit = walrus ? FIT_WALRUS : FIT_MANTA;
    uint8_t state = U8((walrus ? WALRUS_STATES : MANTA_STATES) + unit - 1);
    const uint8_t *places, *stock;
    uint8_t i, n, y;

    window_fill(BACK);
    box(P(0, 0), 192, 10, HEAD);
    ink = WHITE;
    paper = CLEAR;
    if (state != 4) {
        text(PAGE_ORIG_2, text_at(STATES, state ? state : walrus ? 0 : 4), P(2, 2));
        return;
    }
    text(PAGE_ORIG_2, walrus ? 0xAEEB : 0xAEF8, P(8, 3));

    n = walrus ? FIT_WALRUS_ITEM : FIT_MANTA_ITEM;
    weapon = walrus ? n : n + 8;
    button(0x73E0, 8, 16, AMBER, STRIPE, EDGE);
    button(0x7470, 32, 16, AMBER, STRIPE, EDGE);
    button(0x7490, 56, 16, AMBER, STRIPE, EDGE);
    button(weapon_icon(n), 80, 16, WHITE, SELECT, WHITE);

    box(P(7, 39), 101, 50, PANEL);
    frame(P(7, 39), 101, 50, EDGE);
    solid(text_at(DRAWINGS, weapon), weapon_faces[weapon], BLACK);
    ink = CYAN;
    text(PAGE_ORIG_2, 0xAECF, P(9, 43));
    text(PAGE_ORIG_2, 0xAED7, P(9, 49));
    text(PAGE_ORIG_2, 0xAEE6, P(9, 55));
    ink = WHITE;
    text(PAGE_ORIG_2, text_at(NAMES, weapon), P(41, 43));
    /* text() has mapped another bank. The count of lines is after the name. */
    orig_map(PAGE_ORIG_2);
    n = *ORIG(text_next);
    text_next++;
    ink = PALE;
    for (i = 0, y = 64; i != n; i++, y += 6)
        text(PAGE_ORIG_2, text_next, P(10, y));
    stock = AT(WEAPON_STOCK + 2 * weapon);
    digits(number, stock[1], "0");
    ink = WHITE;
    text_own(number, P(41, 49));
    digits(number, stock[0], "");
    ink = stock[0] ? WHITE : BAD;
    text_own(number, P(41, 55));

    solid(walrus ? 0xDEBE : 0xDEFE, walrus ? walrus_faces : manta_faces, CYAN);
    places = AT(WEAPON_PLACES);
    if (!walrus || places[0] != 0xFF)
        place(places[0], 144, 40);
    place(places[1], 128, 64);
    place(places[2], 160, 64);
    fuel(U8((walrus ? 0xB8D2 : 0xB8D5) + unit - 1));
}
