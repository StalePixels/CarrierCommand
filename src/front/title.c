/* The title page (0x888E of the original's bank 2).
 *
 * The page is made once, in the pages PAGE_TITLE: a sea scene, the name in letters of our own over those of the
 * original, its texts and the three choices. Each picture is a copy of it with the carrier on the sea. */
#include <string.h>
#include "front/inside.h"
#include "panel/panel.h"
#include "game/rnd.h"
#ifndef HOST
#include "dma/dma.h"
#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#endif

/* The original's texts, bank 4. */
#define TEXT_PRESENTS 0xD89F
#define TEXT_NAME 0xD8BA                /* 15 letters with no codes */
#define TEXT_COPYRIGHT 0xD8CA
#define TEXT_AUTHORS 0xD8F0
#define TEXT_CHOICES 0xE206             /* seven lines; two bytes between them */
#define FONT_TALL 0xD7AF                /* 7 bytes a letter */
#define TITLE_RECORD 0x89FA             /* bank 2: the first 14 bytes of a carrier's record */

#define CHOICES 7
static const uint8_t choice_x[CHOICES] = { 10, 10, 90, 90, 90, 170, 170 };
static const uint8_t choice_y[CHOICES] = { 142, 149, 139, 146, 153, 142, 149 };

/* The carrier turns by 3/256 each turn of the original's loop, 13.2 times a second. */
#define TURN_A_TICK 203
#define TURNS_TO_TUNE 4

/* mode */
#define MAIN 0
#define OPTIONS 1
#define TUNE_ASKED 2
#define TUNE_PLAYS 3

static uint8_t mode;
static uint8_t page_made;
static uint8_t copies;                  /* pictures that need the whole page: 2 at first */
static uint8_t turns_left;
static uint16_t angle;

/* --- the page ----------------------------------------------------------------*/

#define NAME_X 8
#define NAME_Y 14
#define NAME_LETTERS 15
#define DEPTH 3

static uint8_t glyph[9];                /* a letter with an empty row above and below */

/* Is pixel (x, y) of the letter set? x from -1 to 8, y from -1 to 7. */
static uint8_t set(int8_t x, int8_t y)
{
    if (x < 0 || x > 7)
        return 0;
    return glyph[y + 1] << x & 0x80;
}

/* Is point (x, y) of the large letter inside? It is 2 times as wide and 3 times as high, and a corner of the
 * original's pixels is cut or filled, so a slope has no steps. */
static uint8_t inside(uint8_t x, uint8_t y)
{
    int8_t px = x >> 1, py = 0, row = y;
    int8_t to_x = x & 1 ? 1 : -1, to_y;

    while (row >= 3) {
        row -= 3;
        ++py;
    }
    if (row == 1)
        return set(px, py);
    to_y = row ? 1 : -1;
    if (set(px, py))
        return set(px + to_x, py) || set(px, py + to_y) || set(px - to_x, py + to_y) || set(px + to_x, py - to_y) ||
               !set(px - to_x, py) || !set(px, py - to_y);
    return set(px + to_x, py) && set(px, py + to_y) && !set(px + to_x, py + to_y);
}

/* layer 0: the depth and the outline. layer 1: the face. */
static void letter_draw(uint8_t left, uint8_t layer)
{
    static uint8_t x, y, d;

    for (y = 0; y != 21; ++y)
        for (x = 0; x != 16; ++x) {
            if (!inside(x, y))
                continue;
            if (layer) {
                dot(left + x, NAME_Y + y, T_LOGO + (y >> 1));
                continue;
            }
            box(left + x - 1, NAME_Y + y - 1, 3, 3, T_EDGE);
            for (d = 1; d <= DEPTH; ++d)
                box(left + x + d, NAME_Y + y + d, 1, 1, d == DEPTH ? T_EDGE : T_SIDE);
        }
}

void rows_tint(uint8_t x, uint8_t y, uint8_t end, uint8_t first)
{
    static uint8_t n, i;
    uint8_t *to;

    for (n = 0; n != 5; ++n, ++y) {
#ifdef HOST
        to = host_picture[picture + (y >> 5)] + ((y & 31) << 8 | x);
#else
        third_map(y >> 6);
        to = (uint8_t *)((uint16_t)(y & 63) << 8 | x);
#endif
        for (i = x; i != end; ++i, ++to)
            if (*to == T_SMALL)
                *to = first + n;
    }
}

static void name_draw(void)
{
    static uint8_t n, layer, x;
    const uint8_t *from;

    for (layer = 0; layer != 2; ++layer) {
        x = NAME_X;
        for (n = 0; n != NAME_LETTERS; ++n) {
            orig_map(PAGE_ORIG_4);
            from = ORIG(TEXT_NAME + n);
            if (*from != ' ') {
                from = ORIG(FONT_TALL) + 7 * (*from - 'A');
                memcpy(glyph + 1, from, 7);
                letter_draw(x, layer);
            }
            x += 16;
        }
    }
}

/* A plate with a rim, for 72 by 24 pixels of text. */
static void plate(uint8_t x)
{
    static uint8_t n;

    for (n = 0; n != 8; ++n)
        box(x, 136 + 3 * n, 72, 3, T_PLATE + n);
    frame(x - 1, 135, 74, 26, T_RIM);
}

static void tiny(uint16_t at, uint8_t x, uint8_t y, uint8_t end)
{
    ink = 0;
    text_tiny(PAGE_ORIG_4, at, x + 1, y + 1);
    ink = T_SMALL;
    text_tiny(PAGE_ORIG_4, at, x, y);
    rows_tint(x, y, end, T_ICE);
}

static void page_make(void)
{
    static uint8_t n;
    static uint16_t at;
    uint8_t hidden = picture;

    picture = PAGE_TITLE;
    paper = CLEAR;
    ink = 0;
    text(PAGE_ORIG_4, TEXT_PRESENTS, 51, 5);
    ink = T_SMALL;
    text(PAGE_ORIG_4, TEXT_PRESENTS, 50, 4);
    rows_tint(50, 4, text_x, T_GOLD);
    name_draw();
    tiny(TEXT_COPYRIGHT, 54, 43, 202);
    tiny(TEXT_AUTHORS, 42, 51, 214);
    for (n = 8; n != 248; n += 80)
        plate(n);
    at = TEXT_CHOICES;
    for (n = 0; n != CHOICES; ++n) {
        text(PAGE_ORIG_4, at, choice_x[n], choice_y[n]);
        rows_tint(choice_x[n], choice_y[n], text_x, T_ICE);
        at = text_next + 2;
    }
    picture = hidden;
}

/* --- what the host does in another way ---------------------------------------*/


#ifdef HOST
#define border(colour) ((void)0)
static void palette_title(void) { }
static void loading_show(void) { }
static void shine_step(void) { }

static void rows_copy(uint8_t from, uint8_t count)
{
    memcpy(host_picture[picture + from], host_picture[PAGE_TITLE + from], (size_t)count * 8192);
}
#else
/* The colour round Layer 2, RRRGGGBB. */
#define border(colour) ZXN_NEXTREG(REG_FALLBACK_COLOR, colour)

/* The palettes come from the card, with the interrupts off. */
static void palette_title(void)
{
    uint8_t irq = sp_irq_save();

    slots_home();
    load_palette(SET_TITLE, RPC_SELECT_LAYER_2_PALETTE_0);
    sp_irq_restore(irq);
}

/* The original loading screen goes to PICTURE_A, with its own palette. */
static void loading_show(void)
{
    uint8_t irq = sp_irq_save();

    slots_home();
    sp_far8(loading_load, SPO_PAGE_DISK);
    sp_irq_restore(irq);
}

/* Pages of 32 rows of the title to the hidden picture. */
static void rows_copy(uint8_t from, uint8_t count)
{
    uint8_t old2 = sp_mmu_slot_get(2), old3 = sp_mmu_slot_get(3);

    for (; count; --count, ++from) {
        sp_mmu_slot_map(2, PAGE_TITLE + from);
        sp_mmu_slot_map(3, picture + from);
        sp_dma_copy((const void *)0x4000, (void *)0x6000, 0x2000);
    }
    sp_mmu_slot_map(2, old2);
    sp_mmu_slot_map(3, old3);
}

/* RRRGGGBB. */
static const uint8_t face[T_LOGO_ROWS] = { 0xFF, 0xDF, 0xBF, 0x9F, 0x7B, 0x57, 0x9B, 0xD6, 0xF5, 0xF0, 0xCC };

/* The name is white and yellow in turn in the original. Here a light runs down its letters. */
static void shine_step(void)
{
    static uint8_t shine, n, at, colour;

    shine += title_ticks;
    if (shine >= 100)
        shine -= 100;
    at = shine >> 2;
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, T_LOGO);
    for (n = 0; n != T_LOGO_ROWS; ++n) {
        colour = face[n];
        if (n == at)
            colour = 0xFF;
        else if (n + 1 == at || n == at + 1)
            colour = 0xFE;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, colour);
    }
}
#endif

/* --- the calls -----------------------------------------------------------------*/

static void picture_start(void)
{
    palette_title();
    copies = 2;
    mode = MAIN;
    turns_left = TURNS_TO_TUNE;
}

void *title_open(void)
{
    thing_t *carrier = THING(4);

    layer2_off();
    border(0);
    if (!page_made) {
        page_made = 1;
        page_make();
    }
    orig_map(PAGE_ORIG_2);
    memcpy(EYE, ORIG(TITLE_RECORD), 14);
    memcpy(carrier, ORIG(TITLE_RECORD), 14);
    U8(0xBD87) = 0x0A;                  /* 0x0A0000 to the north */
    EYE->height = 350;
    KEY_STATE = 0;
    GAUGES = 0;
    LAST_KEY = 0;
    GAME_ENDS = 0;
    CLICKS_OFF = 0;
    pointer_shown = 0;
    angle = 0;
    title_ticks = 0;
    title_tune = 0;
    picture_start();
    return 0;
}

static void carrier_turn(void)
{
    uint16_t before = angle;

    rnd();
    angle += TURN_A_TICK * title_ticks;
    U8(0xBD8B) = (uint8_t)(angle >> 8);
    if (angle < before && !--turns_left) {
        turns_left = TURNS_TO_TUNE;
        mode = TUNE_ASKED;
    }
}

static void *tune_step(void)
{
    if (mode == TUNE_ASKED) {
        layer2_off();
        loading_show();
        border(0);
        mode = TUNE_PLAYS;
        return RESULT(TITLE_TUNE);
    }
    layer2_on();
    if (title_tune && !(KEY_STATE & 2))
        return RESULT(TITLE_STILL);
    /* The key that ends the tune is a choice only while it is still down. */
    layer2_off();
    border(0);
    KEY_STATE = 0;
    LAST_KEY = 0;
    title_tune = 0;
    picture_start();
    return RESULT(TITLE_QUIET);
}

void *title_step(void)
{
    uint8_t r = TITLE_SHOW;

    /* The loading screen goes to PICTURE_A only, so that one must be the hidden one. */
    if (mode == TUNE_PLAYS || (mode == TUNE_ASKED && picture == PICTURE_A))
        return tune_step();
    /* The display has a picture of the title from the second one on. */
    if (copies == 1)
        layer2_on();
    if (copies) {
        --copies;
        rows_copy(0, 6);
    } else if (mode != OPTIONS)
        rows_copy(2, 2);
    if (mode == OPTIONS) {
        r = options_step();
        options_draw();                 /* on both pictures, when something is new */
        if (r == TITLE_SHOW)
            shine_step();
        return RESULT(r);
    }
    shine_step();
    view_title(angle);
    carrier_turn();
    if (LAST_KEY == 'A')
        r = TITLE_ACTION;
    else if (LAST_KEY == 'S')
        r = TITLE_STRATEGIC;
    else if (LAST_KEY == 'O') {
        options_open();
        mode = OPTIONS;
    }
    return RESULT(r);
}
