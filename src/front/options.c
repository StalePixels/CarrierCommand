/* The options: the device, and the nine keys (0xD110 of the original's bank 4). */
#include <string.h>
#include "front/inside.h"

#define FILE_NAME "CARRIER.CFG"
#define FIRST_LETTERS 0xAD6B            /* bank 2: the letters of the first nine keys */

/* The original's texts, bank 4. */
#define TEXT_HEADING 0xDDE8
#define TEXT_CHOICES 0xDDF8             /* five devices, then the key page; two bytes between them */
#define TEXT_KEYS 0xE247                /* nine, then the question */

/* DEFINE_STEP */
#define ASK_RIGHT 1
#define TAKE_KEYS 2

/* WORKAROUND(z88dk bank-array-integer-range): the plain form is the arrays themselves. */
static uint8_t letters_body[KEYS + 1];
uint8_t *key_letters = letters_body;
static uint8_t file_body[5 + 2 * KEYS + KEYS];
static uint8_t *file = file_body;       /* CCO1, the device, the pairs of the keys, their letters */

static const uint8_t sign[4] = { 'C', 'C', 'O', '1' };
static uint8_t draws;                   /* pictures that do not have the page as it is now */
static uint8_t next;                    /* the key that is wanted, KEYS when all are there */

static void file_fill(void)
{
    memcpy(file, sign, 4);
    file[4] = DEVICE;
    memcpy(file + 5, AT(KEY_PAIR), 2 * KEYS);
    memcpy(file + 5 + 2 * KEYS, key_letters, KEYS);
}

void *options_read(void)
{
    orig_map(PAGE_ORIG_2);
    memcpy(key_letters, ORIG(FIRST_LETTERS), KEYS);
    key_letters[KEYS] = 0;
    if (card_small_read(FILE_NAME, file, sizeof file_body) && !memcmp(file, sign, 4)) {
        DEVICE = file[4];
        memcpy(AT(KEY_PAIR), file + 5, 2 * KEYS);
        memcpy(key_letters, file + 5 + 2 * KEYS, KEYS);
    }
    file_fill();
    return 0;
}

/* Writes the file when something is not as it was at the last read or write. */
static void options_keep(void)
{
    if (file[4] == DEVICE && !memcmp(file + 5, AT(KEY_PAIR), 2 * KEYS))
        return;
    file_fill();
    card_small_write(FILE_NAME, file, sizeof file_body);
}

void options_open(void)
{
    DEFINE_STEP = 0;
    draws = 2;
}

/* One letter for one of the nine keys. */
static void key_take(void)
{
    uint8_t key, i;
    uint16_t place;

    key = LAST_KEY;
    place = KEY_PLACE;
    if (!(KEY_STATE & 1) || key == 4)
        return;
    if (key < 4)
        key += 0x95;
    for (i = 0; i != next; ++i)
        if (key_letters[i] == key)
            break;
    if (i == next) {
        key_letters[next] = key;
        U16(KEY_PAIR + 2 * next) = place;
        ++next;
        draws = 2;
    }
    KEY_STATE = 0;
    LAST_KEY = 0;
}

uint8_t options_step(void)
{
    uint8_t key = LAST_KEY, step = DEFINE_STEP, device = DEVICE;

    PAGE = 0xFF;
    switch (DEFINE_STEP) {
    case 0:
        if (key == '0')
            DEFINE_STEP = ASK_RIGHT;
        else if (key >= '1' && key <= '5')
            DEVICE = key - '1';
        break;
    case ASK_RIGHT:
        if (key == 'Y')
            DEFINE_STEP = 0;
        else if (key == 'N') {
            KEY_STATE = 0;
            DEFINE_STEP = TAKE_KEYS;
            next = 0;
        }
        break;
    default:
        if (next == KEYS)
            DEFINE_STEP = ASK_RIGHT;
        else
            key_take();
    }
    if (step != DEFINE_STEP || device != DEVICE)
        draws = 2;
    if (DEFINE_STEP)
        return 0;
    if (LAST_KEY != 'S' && LAST_KEY != 'A')
        return 0;
    options_keep();
    return LAST_KEY == 'S' ? TITLE_STRATEGIC : TITLE_ACTION;
}

/* The plate is below the name of the game. In the original it is the window. */
#define PLATE_Y 38
#define LINE_X 80                       /* 49 in the window */
#define BAR_X 72
#define BAR_W 112                       /* 14 cells */
#define KEY_X 144

static void bar(uint8_t y)
{
    box(BAR_X, y - 1, BAR_W, 7, 9);
}

/* A text of the original with a colour for each row. text_next is after it. */
static void line(uint16_t at, uint8_t x, uint8_t y, uint8_t first)
{
    text(PAGE_ORIG_4, at, x, y);
    rows_tint(x, y, text_x, first);
}

static void keys_draw(void)
{
    static uint8_t n, y;
    static uint16_t at;
    static char letter[2];

    at = TEXT_KEYS;
    y = PLATE_Y + 17;
    for (n = 0; n != KEYS; ++n) {
        if (DEFINE_STEP == TAKE_KEYS && n == next)
            bar(y);
        line(at, LINE_X, y, T_ICE);
        at = text_next + 2;
        letter[0] = (char)key_letters[n];
        text_own(letter, KEY_X, y);
        rows_tint(KEY_X, y, text_x, T_GOLD);
        y += 8;
    }
    if (DEFINE_STEP == ASK_RIGHT)
        line(at, 32 + 33, PLATE_Y + 4, T_GOLD);
}

void options_draw(void)
{
    static uint8_t n, y;
    static uint16_t at;

    if (!draws)
        return;
    --draws;
    for (n = 0; n != 8; ++n)
        box(32, PLATE_Y + 12 * n, 192, 12, T_PLATE + n);
    frame(32, PLATE_Y, 192, 96, T_RIM);
    paper = CLEAR;
    ink = T_SMALL;
    if (DEFINE_STEP) {
        keys_draw();
        return;
    }
    line(TEXT_HEADING, 32 + 57, PLATE_Y + 4, T_GOLD);
    at = TEXT_CHOICES;
    y = PLATE_Y + 25;
    for (n = 0; n != 6; ++n) {
        if (n == 5)
            y += 8;
        if (n == DEVICE)
            bar(y);
        line(at, LINE_X, y, T_ICE);
        at = text_next + 2;
        y += 8;
    }
}
