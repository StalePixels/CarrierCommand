/* Pages 0 to 3: save a game, load one, surrender, delete a saved game.
 *
 * The original has its games on a floppy: it asks for the disk and a key before the work, and page 3 makes a disk
 * ready for games. Here the games are files, so the work follows the name, and page 3 deletes one of them. */
#include <string.h>
#include "front/inside.h"
#include "panel/panel.h"
#include "panel/ports.h"
#include "pages/inside.h"

/* The original's texts, bank 4. */
#define TEXT_CONTINUE 0xDD17
#define TEXT_BAD_NAME 0xDD26
#define TEXT_ASK_NAME 0xDD30
#define TEXT_LOADED 0xDD66
#define TEXT_SAVED 0xDD70
#define TEXT_ERROR 0xDD79
#define TEXT_FULL 0xDD9A
#define TEXT_MISSING 0xDDC4
#define TEXT_ASK_SURRENDER 0xDDD5
#define TEXT_SURRENDERED 0xDD01

/* NAME_STEP. The interrupt types the name at step 0 and goes to 1 at ENTER. 2 is not used here: the original
 * waits there for the disk. */
#define TEST_NAME 1
#define WORK 3
#define DONE 4

/* DISK_STEP. The panel sets 0 at the entry to page 3. */
#define OPENED 0
#define CHOOSE 1

/* The list: 3 columns of 8 names on a sheet. */
#define ROWS_ON_SHEET 8
#define SHEET 24
#define LIST_X 40
#define LIST_Y 40
#define COLUMN_W 60
#define ROW_H 8                         /* front_click shifts by 3 */
#define SHEET_X 200                     /* "1-3": a click goes to the next sheet */
#define SHEET_Y 105
#define DELETE_X 142                    /* after the question of page 3 */
#define NONE 0xFF


static uint8_t list_right;              /* 0: the folder must be read */
static uint8_t first;                   /* on the display: a multiple of SHEET */
static uint8_t chosen = NONE;           /* on page 3 */
static uint8_t deleted;                 /* the last choice of page 3 is gone */

static void list_read(void)
{
    if (list_right)
        return;
    list_right = 1;
    card_list();
    if (first >= games_count)
        first = 0;
}

/* Copies the typed name without its cursor. */
static void name_get(char *to)
{
    uint8_t n = NAME_LENGTH;

    memcpy(to, AT(NAME_TEXT), n);
    to[n] = 0;
}

/* The game with the name that is typed. */
static uint8_t name_find(void)
{
    static char name[NAME_ROOM];
    uint8_t n;

    name_get(name);
    for (n = 0; n != games_count; ++n)
        if (!strcmp(games[n], name))
            return n;
    return NONE;
}

static uint8_t choice(void)
{
    return PAGE == 3 ? chosen : name_find();
}

static void choose(uint8_t n)
{
    uint8_t length;

    first = n - n % SHEET;
    if (PAGE == 3) {
        chosen = n;
        deleted = 0;
        KEY_STATE &= 0xFE;                /* only a key after the choice deletes it */
        return;
    }
    length = (uint8_t)strlen(games[n]);
    interrupts_off();
    memcpy(AT(NAME_TEXT), games[n], length);
    NAME_LENGTH = length;
    NAME_CURSOR = NAME_TEXT + length;
    interrupts_on();
}

/* The cursor keys: 5 left, 6 down, 7 up, 8 right. */
static void cursor_keys(void)
{
    uint8_t n;

    if (!(KEY_STATE & 1) || LAST_KEY < '5' || LAST_KEY > '8' || !games_count)
        return;
    KEY_STATE &= 0xFE;
    n = choice();
    if (n == NONE) {
        choose(first);
        return;
    }
    switch (LAST_KEY) {
    case '5':
        if (n < ROWS_ON_SHEET)
            return;
        n -= ROWS_ON_SHEET;
        break;
    case '6':
        ++n;
        break;
    case '7':
        if (!n)
            return;
        --n;
        break;
    default:
        n += ROWS_ON_SHEET;
    }
    if (n < games_count)
        choose(n);
}

void *front_click(void)
{
    uint8_t x = CLICK_X, y = CLICK_Y, n;

    if (PAGE == 1) {
        if (NAME_STEP)
            return 0;
    } else if (PAGE != 3 || DISK_STEP != CHOOSE)
        return 0;
    if (y >= LIST_Y + ROWS_ON_SHEET * ROW_H) {
        if (games_count > SHEET && x >= SHEET_X - 4) {
            first += SHEET;
            if (first >= games_count)
                first = 0;
        }
        return 0;
    }
    /* A place before the list is a large number here. */
    x -= LIST_X;
    y -= LIST_Y;
    if (y >= ROWS_ON_SHEET * ROW_H)
        return 0;
    if (x >= 3 * COLUMN_W)
        return 0;
    n = first + (y >> 3);
    while (x >= COLUMN_W) {
        x -= COLUMN_W;
        n += ROWS_ON_SHEET;
    }
    if (n >= games_count)
        return 0;
    /* A second click on a name is ENTER. */
    if (PAGE == 1 && n == name_find())
        NAME_STEP = TEST_NAME;
    else
        choose(n);
    return 0;
}

static void heading(uint16_t at)
{
    ink = WHITE;
    text(PAGE_ORIG_4, at, 32 + 2, 16 + 2);
}

static void list_draw(void)
{
    static uint8_t n, x, y, now, last;
    static char sheet[4];

    ink = PALE;
    if (!games_count) {
        text_own("EMPTY", LIST_X, LIST_Y + 1);
        return;
    }
    now = choice();
    last = games_count - first > SHEET ? first + SHEET : games_count;
    x = LIST_X;
    y = LIST_Y;
    for (n = first; n != last; ++n) {
        ink = PALE;
        if (n == now) {
            ink = WHITE;
            box(x - 3, y, COLUMN_W - 6, ROW_H - 1, SELECT);
        }
        text_own(games[n], x, y + 1);
        y += ROW_H;
        if (y == LIST_Y + ROWS_ON_SHEET * ROW_H) {
            y = LIST_Y;
            x += COLUMN_W;
        }
    }
    if (games_count > SHEET) {
        sheet[0] = '1' + first / SHEET;
        sheet[1] = '-';
        sheet[2] = '1' + (games_count - 1) / SHEET;
        ink = WHITE;
        text_own(sheet, SHEET_X, SHEET_Y);
    }
}

/* --- pages 0 and 1 -----------------------------------------------------------*/

/* 1 to 8 characters, the first a letter, and no space. */
static uint8_t name_good(void)
{
    const uint8_t *s = AT(NAME_TEXT);
    uint8_t n = NAME_LENGTH;

    if (!n || *s < 'A' || *s > 'Z')
        return 0;
    while (--n)
        if (*++s == ' ')
            return 0;
    return 1;
}

static void name_test(void)
{
    if (!name_good()) {
        NAME_STEP = 0;
        message(TEXT_BAD_NAME);
        return;
    }
    memset(AT(SAVE_NAME), 0, 8);
    memcpy(AT(SAVE_NAME), AT(NAME_TEXT), NAME_LENGTH);
    KEY_STATE = 0;
    NAME_STEP = WORK;
}

static void work(void)
{
    static const uint16_t said[4] = { 0, TEXT_MISSING, TEXT_FULL, TEXT_ERROR };
    static char name[NAME_ROOM];
    uint8_t r;
    uint16_t at;

    memcpy(name, AT(SAVE_NAME), 8);
    if (PAGE) {
        r = card_load(name);
        at = TEXT_LOADED;
    } else {
        r = card_save(name);
        at = TEXT_SAVED;
        list_right = 0;
    }
    if (r)
        at = said[r];
    message(at);
    NAME_STEP = DONE;
}

static void name_draw(void)
{
    uint8_t *cursor;

    interrupts_off();
    cursor = AT(NAME_CURSOR);
    cursor[0] = TICKS & 16 ? 0x7F : ' ';
    cursor[1] = 0;
    interrupts_on();
    ink = WHITE;
    text_own((const char *)AT(NAME_TEXT), 32 + 72, PAGE ? 16 + 12 : 16 + 40);
}

static void name_page(void)
{
    if (PAGE)
        list_read();
    switch (NAME_STEP) {
    case 0:
        heading(TEXT_ASK_NAME);
        if (PAGE)
            cursor_keys();
        name_draw();
        break;
    case TEST_NAME:
        heading(TEXT_ASK_NAME);
        name_test();
        break;
    case WORK:
        work();
        return;
    default:
        heading(TEXT_CONTINUE);
        return;
    }
    if (PAGE)
        list_draw();
}

/* --- page 2 ------------------------------------------------------------------*/

/* Only a key that goes down on this page counts. In the original, an S from before it ends the game at once. */
static void surrender_page(void)
{
    static uint8_t page_was, ready = 1;

    if (page_was != page_new) {
        page_was = page_new;
        ready = 0;
    }
    if (SURRENDERED) {
        message_last(TEXT_SURRENDERED);
        return;
    }
    heading(TEXT_ASK_SURRENDER);
    if (!ready) {
        if (KEY_STATE & 2)              /* a key is still down */
            return;
        LAST_KEY = 0;
        ready = 1;
        return;
    }
    if (LAST_KEY == 'S') {
        SURRENDERED = 1;
        CLICKS_OFF = 1;
    }
}

/* --- page 3 ------------------------------------------------------------------*/

static void delete_page(void)
{
    if (DISK_STEP == OPENED) {
        DISK_STEP = CHOOSE;
        chosen = NONE;
        deleted = 0;
        KEY_STATE &= 0xFE;
    }
    list_read();
    cursor_keys();
    if (chosen != NONE && KEY_STATE & 1) {
        KEY_STATE &= 0xFE;
        if (LAST_KEY == 'Z') {
            if (card_delete(games[chosen]) == CARD_DONE)
                deleted = 1;
            else
                message(TEXT_ERROR);
            chosen = NONE;
            list_right = 0;
            list_read();
        }
    }
    ink = WHITE;
    if (chosen != NONE) {
        text_own("PRESS Z TO DELETE", 32 + 2, 16 + 2);
        text_own(games[chosen], DELETE_X, 16 + 2);
    } else
        text_own(deleted ? "DELETED" : "DELETE A GAME", 32 + 2, 16 + 2);
    list_draw();
}

void *front_page(void)
{
    window_fill(BACK);
    box(32, 16, 192, 9, HEAD);
    paper = CLEAR;
    switch (PAGE) {
    case 0:
    case 1:
        name_page();
        break;
    case 2:
        surrender_page();
        break;
    default:
        delete_page();
    }
    return 0;
}
