/* Stores, messages, information, drones, the disk pages, the game-over box. In the second bank of the pages. */
#include "pages/inside.h"

/* The ground of a page and its bar for the heading. */
static void heading(uint8_t rows)
{
    window_fill(BACK);
    box(P(0, 0), 192, rows, HEAD);
    box(P(0, rows), 192, 1, EDGE);
    ink = WHITE;
    paper = CLEAR;
}

/* --- stores --------------------------------------------------------------- */

/* Bank 4: the names of the 19 items, and the heading of each list. */
static const uint16_t items[ITEMS] = {
    0xE0BB, 0xE0BD, 0xE0C0, 0xE0C2, 0xE0C5, 0xE0C8, 0xE0D3, 0xE0D5, 0xE0D7, 0xE0D9,
    0xE0DB, 0xE0DF, 0xE0E3, 0xE0E7, 0xE0EB, 0xE0ED, 0xE0EF, 0xE0F1, 0xE0F3
};
static const uint16_t lists[5] = { 0xE10F, 0xE0F5, 0xE101, 0xE115, 0xE0F8 };
/* Where the carrier has its stock of each item: the low byte, the high one is 0xBB. */
static const uint8_t aboard[ITEMS] = {
    0x91, 0x93, 0x87, 0x89, 0x8B, 0x30, 0x8F, 0x8D, 0x7D, 0x31,
    0x7F, 0x85, 0x83, 0x81, 0x32, 0x33, 0x34, 0x35, 0x36
};

/* The arrows of the production list: a square of a button with a wedge. */
static void arrow(uint8_t x, uint8_t up)
{
    uint8_t i;

    box(P(x, 81), 11, 7, STRIPE);
    frame(P(x, 81), 11, 7, EDGE);
    for (i = 0; i != 3; i++)
        box(P(x + 5 - i, up ? 83 + i : 85 - i), 1 + 2 * i, 1, AMBER);
}

static void stores(void)
{
    static const uint8_t letters[3] = { 'H', 'M', 'L' };
    static const uint8_t lights[3] = { ENEMY, WARN_DARK, SELECT };
    static char number[3];
    uint8_t list = STORES_LIST, i, k, x, y, value, ground, colour;

    heading(7);
    text(PAGE_ORIG_4, 0xE02E, P(2, 2));
    ink = AMBER;
    text(PAGE_ORIG_4, lists[list], P(48, 2));
    for (i = 0, x = 0, y = 8; i != ITEMS; i++, y += 8) {
        if (i == 10) {
            x = 96;
            y = 8;
        }
        value = list == 0 ? U8(0xBB00 + aboard[i])
              : list == 2 ? U8(PRIORITY + i)
              : U8((list == 3 ? PRODUCTION : STOCKPILE) + i);
        ground = i & 1 ? STRIPE : PANEL;
        box(P(x + 32, y), 64, 7, i & 1 ? BACK : PANEL);
        if (list == 2) {
            for (k = 0; k != 3; k++) {
                box(P(x + 8 + 8 * k, y), 7, 7, k == (uint8_t)(2 - value) ? lights[k] : ground);
                ink = k == (uint8_t)(2 - value) ? WHITE : STEEL;
                number[0] = letters[k];
                number[1] = 0;
                text_own(number, x + 32 + 9 + 8 * k, y + 16 + 2);
            }
            ink = PALE;
        } else {
            colour = !value ? STEEL : value < 3 ? WARN : WHITE;
            if (list == 3 && i == PRODUCTION_ITEM) {
                ground = SELECT;
                colour = WHITE;
            } else if (list == 4)       /* a click takes one: a button for each */
                ground = i & 1 ? OWN_DARK : OWN;
            box(P(x + 8, y), 23, 7, ground);
            number[0] = value >= 10 ? '0' + value / 10 % 10 : ' ';
            number[1] = '0' + value % 10;
            number[2] = 0;
            ink = colour;
            text_own(number, x + 32 + 18, y + 16 + 2);
            ink = value ? PALE : DIM;
        }
        text(PAGE_ORIG_4, items[i], x + 32 + 34, y + 16 + 2);
    }
    if (list == 3) {
        arrow(104, 1);
        arrow(116, 0);
    }
}

/* --- messages ------------------------------------------------------------- */

/* Bank 2: the text of each warning. */
static const uint16_t warnings[32] = {
    0xADB8, 0xADBD, 0xADC2, 0xADC7, 0xADCD, 0xADD3, 0xADD9, 0xADDF, 0xADE5, 0xADEB, 0xADF0,
    0xADF5, 0xADFA, 0xAE00, 0xAE06, 0xAE0C, 0xAE12, 0xAE18, 0xAE1E, 0xAE24, 0xAE2A, 0xAE30,
    0xAE39, 0xAE41, 0xAE4D, 0xAE52, 0xAE58, 0xAE5E, 0xAE6C, 0xAE76, 0xAE8F, 0xAEA0
};
/* Their weight: 2 a loss, 1 a danger, 0 good news. */
static const uint8_t weights[32] = {
    1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 2, 2, 1, 1, 1, 1, 1, 1, 2, 1, 2, 1, 2, 2, 2, 0, 2, 2, 0
};

static void messages(void)
{
    static const uint8_t lights[3] = { GOOD, WARN, BAD };
    static char clock[5];
    const uint8_t *age = AT(WARNINGS);
    uint8_t n, i, best, most, before = 0xFF, before_at = 0, y, t;

    heading(9);
    text(PAGE_ORIG_2, 0xADA8, P(65, 3));
    /* The largest age first, and of equal ones the higher number. */
    for (n = 0, y = 13; n != 10; n++, y += 8) {
        most = 0;
        best = 0;
        for (i = 0; i != 32; i++) {
            t = age[i] & 0x7F;
            if (t && t >= most && (t < before || (t == before && i < before_at))) {
                most = t;
                best = i;
            }
        }
        if (!most)
            break;
        before = most;
        before_at = best;
        box(P(3, y), 186, 7, n & 1 ? STRIPE : PANEL);
        box(P(3, y), 3, 7, lights[weights[best]]);
        clock[0] = '0' + most / 60;
        clock[1] = ':';
        most %= 60;
        clock[2] = '0' + most / 10;
        clock[3] = '0' + most % 10;
        clock[4] = 0;
        ink = DIM;
        text_own(clock, P(9, y + 2));
        ink = weights[best] == 2 ? ENEMY_LIGHT : weights[best] ? AMBER : GOOD;
        text(PAGE_ORIG_2, warnings[best], P(41, y + 2));
    }
    if (!n) {
        ink = DIM;
        text(PAGE_ORIG_4, 0xE034, P(9, 15));
    }
}

/* --- information ---------------------------------------------------------- */

static char *number(char *s, uint8_t n)
{
    if (n >= 100)
        *s++ = '0' + n / 100;
    if (n >= 10)
        *s++ = '0' + n / 10 % 10;
    *s++ = '0' + n % 10;
    return s;
}

#define STATE_WORDS 0xCA09              /* bank 3 */
#define WEAPON_WORDS 0xCA12

static void unit(uint8_t n, uint8_t x, uint8_t y)
{
    static const uint8_t state_colours[5] = { CYAN, WARN, GOOD, BAD, OWN_LIGHT };
    static char line[12];
    uint8_t manta = VIEW == 4;
    uint8_t state = U8((manta ? MANTA_STATES : WALRUS_STATES) + n);
    const uint8_t *thing = AT(U16((manta ? MANTA_THINGS : WALRUS_THINGS) + 2 * n));
    const uint8_t *load = AT((manta ? MANTA_PLACES : WALRUS_PLACES) + 4 * n);
    uint8_t condition, i, word, missiles = 0, weight = 0, top = y;
    char *s;

    box(x + 32, y + 14, 94, y == 55 ? 42 : 43, PANEL);
    box(x + 32, y + 14, 94, 7, STRIPE);
    ink = WHITE;
    line[0] = manta ? (char)0x84 : (char)0x83;
    line[1] = ' ';
    line[2] = '1' + n;
    line[3] = 0;
    text_own(line, P(x + 2, y));

    ink = DIM;
    text(PAGE_ORIG_2, 0xAD36, P(x + 2, y + 6));
    /* A place in the list of words: for a vehicle aboard it depends on what it does. */
    word = state;
    i = thing[26];
    if (!state && (!i || i > 2))
        word = (manta ? 5 : 7) + !i;
    orig_map(PAGE_ORIG_3);
    word = *ORIG(STATE_WORDS + word);
    line[0] = (char)word;
    line[1] = 0;
    ink = state_colours[state];
    text_own(line, P(x + 2 + 6 * 6, y + 6));
    if (state == 3)
        return;

    condition = state & 5 ? U8((manta ? 0xB996 : 0xB993) + n) : thing[30];
    line[0] = (char)0x8E;
    line[1] = ':';
    line[2] = 0;
    ink = DIM;
    text_own(line, P(x + 2, y + 12));
    s = number(line, condition);
    *s++ = '%';
    *s = 0;
    ink = condition < 33 ? BAD : condition < 67 ? WARN : GOOD;
    text_own(line, P(x + 2 + 7 * 6, y + 12));
    box(P(x + 70, y + 12), 21, 5, BLACK);
    i = condition > 100 ? 21 : (uint8_t)((uint16_t)condition * 21 / 100);
    if (i)
        box(P(x + 70, y + 13), i, 3, ink);
    if (state == 1)
        return;

    /* The weapons are under the line of the weight. */
    ink = PALE;
    y += 24;
    for (i = 0; i != 3; i++) {
        uint8_t code = load[i];
        if (code == 0xFF)
            continue;
        if (manta)
            code += 8;
        weight += U8(WEAPON_STOCK + 1 + 2 * code);
        if (code < 5) {
            orig_map(PAGE_ORIG_3);
            word = *ORIG(WEAPON_WORDS + code);
        } else if (code < 8) {
            missiles += code - 4;
            continue;
        } else if (code < 10)
            word = code == 8 ? 0xB6 : 0xB5;
        else {
            missiles += code == 10 ? 1 : 3;
            continue;
        }
        line[0] = (char)word;
        line[1] = 0;
        text_own(line, P(x + 10, y));
        y += 6;
    }
    if (missiles) {
        if (!(state & 5) && thing[25] & 0x80)   /* the Manta has fired one of them */
            missiles--;
        line[0] = manta ? (char)0x93 : (char)0x94;
        line[1] = ' ';
        line[2] = '0' + missiles;
        line[3] = 0;
        text_own(line, P(x + 10, y));
    }
    /* The text has a number of four digits as an example. The right one goes over it. */
    ink = DIM;
    text(PAGE_ORIG_2, 0xAD49, P(x + 2, top + 18));
    s = weight ? number(line, weight) : line;
    *s++ = '0';
    *s++ = 'K';
    *s++ = 'G';
    while (s < line + 6)
        *s++ = ' ';
    *s = 0;
    ink = WHITE;
    paper = PANEL;
    text_own(line, P(x + 2 + 8 * 6, top + 18));
    paper = CLEAR;
}

static void information(void)
{
    heading(8);
    text(PAGE_ORIG_4, 0xDCED, P(2, 2));
    unit(0, 0, 11);
    unit(1, 96, 11);
    unit(2, 0, 55);
}

/* --- drones --------------------------------------------------------------- */

static void drone_place(uint16_t at, uint8_t on, uint8_t cross)
{
    int16_t x = 32 + 96 + S8(at + 1), y = 16 + 48 - S8(at);

    if (!on)
        return;
    if (cross) {
        window_line(x - 2, y - 2, x + 2, y + 2, AMBER);
        window_line(x - 2, y + 2, x + 2, y - 2, AMBER);
    } else {
        window_line(x - 2, y, x + 2, y, GOOD);
        window_line(x, y - 2, x, y + 2, GOOD);
    }
}

static void drones(void)
{
    uint8_t i;

    heading(8);
    text(PAGE_ORIG_2, 0xB03F, P(2, 2));
    box(P(0, 9), 192, 87, SEA);
    for (i = 24; i < 192; i += 24)
        box(P(i, 9), 1, 87, GRID);
    for (i = 24; i < 96; i += 24)
        box(P(0, i), 192, 1, GRID);
    /* Inside these dots a drone is too near to the ship. */
    for (i = 60; i != 134; i += 2) {
        dot(P(i, 28), CYAN);
        dot(P(i, 68), CYAN);
    }
    for (i = 30; i != 68; i += 2) {
        dot(P(60, i), CYAN);
        dot(P(132, i), CYAN);
    }
    box(P(68, 37), 56, 23, STEEL);
    frame(P(68, 37), 56, 23, STEEL_LIGHT);
    box(P(73, 43), 11, 11, STEEL_DARK);
    frame(P(73, 43), 11, 11, CYAN);
    box(P(93, 45), 7, 7, STEEL_DARK);
    frame(P(93, 45), 7, 7, CYAN);
    window_line(W(114, 40), W(122, 48), CYAN);
    window_line(W(122, 48), W(114, 56), CYAN);
    drone_place(0xB967, 1, 1);
    drone_place(0xB969, 1, 1);
    drone_place(0xB975, DRONE_STATE(1), 0);
    drone_place(0xB977, DRONE_STATE(2), 0);
}

/* --- the disk pages ------------------------------------------------------- */

static void disk(uint8_t page)
{
    uint8_t step = NAME_STEP;

    if (page == 2 && SURRENDERED) {
        window_fill(BACK);
        return;
    }
    heading(9);
    switch (page) {
    case 0: case 1:
        if (step < 2) {
            text(PAGE_ORIG_4, 0xDD30, P(2, 2));
            box(P(68, 35), 62, 15, PANEL);
            frame(P(68, 35), 62, 15, EDGE);
            if (!step) {
                ink = AMBER;
                text_own((const char *)AT(0xB9D7), P(72, 40));
            }
        } else
            text(PAGE_ORIG_4, step == 4 ? 0xDD17 : 0xDD43, P(2, 2));
        break;
    case 2:
        text(PAGE_ORIG_4, 0xDDD5, P(2, 2));
        break;
    case 3:
        if (DISK_STEP) {
            text(PAGE_ORIG_4, DISK_STEP == 1 ? 0xDD43 : 0xDD17, P(2, 2));
            break;
        }
        ink = WARN;
        text(PAGE_ORIG_4, 0xE170, P(1, 3));
        text(PAGE_ORIG_4, 0xE18D, P(1, 11));
        ink = AMBER;
        text(PAGE_ORIG_4, 0xE1A6, P(1, 27));
    }
}

void page_2(void)
{
    switch (PAGE) {
    case 0: case 1: case 2: case 3: disk(PAGE); break;
    case 8: stores(); break;
    case 9: messages(); break;
    case 11: drones(); break;
    case 19: case 24: information(); break;
    }
}

/* Over every page, while the game is at its end. */
void game_over_box(void)
{
    const char *score = (const char *)AT(SCORE_TEXT);
    uint8_t n;

    box(P(40, 32), 112, 32, ENEMY);
    frame(P(40, 32), 112, 32, WARN);
    frame(P(42, 34), 108, 28, ENEMY_LIGHT);
    ink = WHITE;
    paper = CLEAR;
    text_tall(PAGE_ORIG_4, 0xD91C, W(48, 40));
    for (n = 0; score[n]; n++)
        ;
    /* In the middle only for some lengths: the original's place, by whole columns and then the rest. */
    ink = AMBER;
    n = 112 - 6 * n;
    text_own(score, P(40 + (n >> 4 << 3) + ((uint8_t)-n >> 1 & 7), 50));
}
