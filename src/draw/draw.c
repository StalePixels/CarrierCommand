/* Drawing on Layer 2 (draw.h). The loops over pixels are in fast.asm. */
#include "draw/draw.h"
#include "game/pages.h"
#ifndef HOST
#include <arch/zxn.h>
#include "spooge.h"
#endif

/* The window on the display. */
#define LEFT 32
#define TOP 16
#define RIGHT 224               /* the first pixel after it */
#define BOTTOM 112

uint8_t picture = PICTURE_B;
uint8_t ink, paper;
uint8_t text_x;
uint16_t text_next;

/* What cell_put and line_put draw (fast.asm). */
extern uint8_t cell_x, cell_y, cell_w, cell_h, cell_step, cell_ink, cell_paper;
extern const uint8_t *cell_from;
extern uint8_t line_x, line_y, line_dx, line_dy, line_up, line_colour;
void cell_put(void);
void line_put(void);
void row_copy(const uint8_t *from, uint8_t *to, uint16_t n) CALLEE;

#ifdef HOST
uint8_t host_picture[96][8192];
const uint8_t *host_orig;
uint8_t host_banks[128][8192];
void (*host_text)(uint8_t font, const char *s, int16_t x, int16_t y);
static uint8_t *rows;
#define PIXEL(x, y) rows[((y) & 63) << 8 | (uint8_t)(x)]
#define SEEN(font, x, y) do { if (host_text) host_text(font, (const char *)letters, x, y); } while (0)

uint8_t cell_x, cell_y, cell_w, cell_h, cell_step, cell_ink, cell_paper;
const uint8_t *cell_from;
uint8_t line_x, line_y, line_dx, line_dy, line_up, line_colour;

void third_map(uint8_t third) { rows = host_picture[picture + 2 * third]; }
void orig_map(uint8_t page) { host_orig = host_banks[page]; }
void slots_home(void) { }

static void set(uint8_t x, uint8_t y, uint8_t colour)
{
    third_map(y >> 6);
    PIXEL(x, y) = colour;
}

void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    for (; h; h--, y++)
        for (int i = 0; i < (w ? w : 256); i++)
            set((uint8_t)(x + i), y, colour);
}

void cell_put(void)
{
    const uint8_t *from = cell_from;
    for (int r = 0; r < cell_h; r++, from += cell_step)
        for (int i = 0; i < cell_w; i++)
            if (*from << i & 128)
                set((uint8_t)(cell_x + i), (uint8_t)(cell_y + r), cell_ink);
            else if (cell_paper != CLEAR)
                set((uint8_t)(cell_x + i), (uint8_t)(cell_y + r), cell_paper);
}

void line_put(void)
{
    uint8_t x = line_x, y = line_y, steep = line_dy > line_dx;
    uint8_t large = steep ? line_dy : line_dx, small = steep ? line_dx : line_dy;
    int rest = large >> 1;
    for (int n = large; ; n--) {
        set(x, y, line_colour);
        if (!n)
            return;
        rest -= small;
        if (steep || rest < 0)
            y = (uint8_t)(line_up ? y - 1 : y + 1);
        if (!steep || rest < 0)
            x++;
        if (rest < 0)
            rest += large;
    }
}

void row_copy(const uint8_t *from, uint8_t *to, uint16_t n)
{
    for (; n; n--, from++, to++)
        if (*from != CLEAR)
            *to = *from;
}
#else
#define PIXEL(x, y) (*(uint8_t *)((uint16_t)((y) & 63) << 8 | (x)))
#define SEEN(font, x, y)
#endif

void window_fill(uint8_t colour) FASTCALL
{
    /* WORKAROUND(z88dk const-sum-overflow-warning): the plain form is RIGHT - LEFT; zsdcc warns. */
    box(LEFT, TOP, (uint8_t)(RIGHT - LEFT), BOTTOM - TOP, colour);
}

void frame(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour) CALLEE
{
    box(x, y, w, 1, colour);
    box(x, (uint8_t)(y + h - 1), w, 1, colour);
    box(x, y, 1, h, colour);
    box((uint8_t)(x + w - 1), y, 1, h, colour);
}

void dot(uint8_t x, uint8_t y, uint8_t colour) CALLEE
{
    third_map(y >> 6);
    PIXEL(x, y) = colour;
}

/* 1 left, 2 right, 4 above, 8 below the window. */
static uint8_t outside(int16_t x, int16_t y)
{
    uint8_t code = 0;

    if (x < LEFT)
        code = 1;
    else if (x >= RIGHT)
        code = 2;
    if (y < TOP)
        code |= 4;
    else if (y >= BOTTOM)
        code |= 8;
    return code;
}

/* The middle of two numbers, with no overflow. */
#define MIDDLE(a, b) (((a) >> 1) + ((b) >> 1) + ((a) & (b) & 1))

/* Moves the end (cut_x, cut_y), outside the window, along the line to (x, y) in it: to the last pixel in the
 * window, by halves. */
static int16_t cut_x, cut_y;
static void end_cut(int16_t x, int16_t y)
{
    int16_t mx, my;

    for (;;) {
        mx = MIDDLE(cut_x, x);
        my = MIDDLE(cut_y, y);
        if ((mx == x && my == y) || (mx == cut_x && my == cut_y))
            break;
        if (outside(mx, my)) {
            cut_x = mx;
            cut_y = my;
        } else {
            x = mx;
            y = my;
        }
    }
    cut_x = x;
    cut_y = y;
}

void window_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t colour) CALLEE
{
    uint8_t a, b, c;
    int16_t t, px, py, qx, qy;

    if (x1 < x0) {
        t = x0; x0 = x1; x1 = t;
        t = y0; y0 = y1; y1 = t;
    }
    a = outside(x0, y0);
    b = outside(x1, y1);
    if (a & b)
        return;
    if (a && b) {
        /* A point of the line that is in the window. */
        px = x0; py = y0; qx = x1; qy = y1;
        for (;;) {
            cut_x = MIDDLE(px, qx);
            cut_y = MIDDLE(py, qy);
            c = outside(cut_x, cut_y);
            if (!c)
                break;
            if ((cut_x == px && cut_y == py) || (cut_x == qx && cut_y == qy))
                return;
            if (c & outside(px, py)) {
                if (c & outside(qx, qy))
                    return;
                px = cut_x;
                py = cut_y;
            } else {
                qx = cut_x;
                qy = cut_y;
            }
        }
        px = cut_x;
        py = cut_y;
    } else {
        px = a ? x1 : x0;
        py = a ? y1 : y0;
    }
    if (a) {
        cut_x = x0;
        cut_y = y0;
        end_cut(px, py);
        x0 = cut_x;
        y0 = cut_y;
    }
    if (b) {
        cut_x = x1;
        cut_y = y1;
        end_cut(px, py);
        x1 = cut_x;
        y1 = cut_y;
    }
    line_x = (uint8_t)x0;
    line_y = (uint8_t)y0;
    line_dx = (uint8_t)(x1 - x0);
    if (y0 == y1) {
        box(line_x, line_y, line_dx + 1, 1, colour);
        return;
    }
    line_up = y1 < y0;
    line_dy = (uint8_t)(line_up ? y0 - y1 : y1 - y0);
    line_colour = colour;
    line_put();
}

void bits(uint8_t x, uint8_t y, uint8_t w, uint8_t h, const uint8_t *from, uint8_t on, uint8_t off) CALLEE
{
    cell_y = y;
    cell_w = 8;
    cell_h = h;
    cell_step = w;
    cell_ink = on;
    cell_paper = off;
    for (; w; w--, x += 8) {
        cell_x = x;
        cell_from = from++;
        cell_put();
    }
}

#ifndef HOST
void picture_put(uint16_t number, uint8_t x, uint8_t y) CALLEE
{
    static pic_t pic;
    const uint8_t *from;

    ZXN_NEXTREGA(REG_MMU2, SPO_PAGE_PICS);
    pic = ((const pic_t *)0x4000)[number];
    orig_map(pic.page);
    from = (const uint8_t *)0x4000 + pic.off;
    for (; pic.h; pic.h--, y++, from += pic.w) {
        third_map(y >> 6);
        row_copy(from, &PIXEL(x, y), pic.w);
    }
}
#endif

/* --- texts ---------------------------------------------------------------- */

/* Where the original has its words (codes 0x80 to 0xD3), in bank 4. */
static const uint16_t word_at[84] = {
    0xDA6C, 0xDA72, 0xDA77, 0xDA7D, 0xDA84, 0xDA8A, 0xDA90, 0xDA9A,
    0xDAA2, 0xDAAA, 0xDAB2, 0xDABB, 0xDAC3, 0xDACA, 0xDAD2, 0xDAD9,
    0xDAE5, 0xDAEE, 0xDAF5, 0xDAFE, 0xDB06, 0xDB10, 0xDB17, 0xDB1C,
    0xDB22, 0xDB28, 0xDB2E, 0xDB35, 0xDB3A, 0xDB3F, 0xDB44, 0xDB4A,
    0xDB50, 0xDB57, 0xDB5F, 0xDB67, 0xDB73, 0xDB78, 0xDB7C, 0xDB83,
    0xDB8A, 0xDB93, 0xDB9B, 0xDBA4, 0xDBAD, 0xDBB5, 0xDBBF, 0xDBC5,
    0xDBCC, 0xDBD6, 0xDBE1, 0xDBEC, 0xDBF3, 0xDBFA, 0xDC01, 0xDC08,
    0xDC0F, 0xDC15, 0xDC1A, 0xDC23, 0xDC2B, 0xDC33, 0xDC39, 0xDC3D,
    0xDC43, 0xDC4C, 0xDC58, 0xDC5F, 0xDC64, 0xDC6C, 0xDC71, 0xDC76,
    0xDC7B, 0xDC7F, 0xDC83, 0xDC87, 0xDC8B, 0xDC90, 0xDC9B, 0xDCA8,
    0xDCAF, 0xDCB4, 0xDCBC, 0xDCC1
};
#define NAME_LOW 0x7A00         /* bank 5: the low byte of the place of each island's name */
#define FONT_SMALL 0x6E28       /* bank 5, 5 bytes a letter */
#define FONT_TINY 0xD5EE        /* bank 4, 5 bytes for two letters */
#define FONT_TALL 0xD7AF        /* bank 4, 7 bytes a letter */

#define LONGEST 48
static uint8_t letters[LONGEST + 1];    /* the text without codes */
static uint8_t count;
static uint8_t cell[14];

/* Writes a text to letters[]. page 0: it is not in a bank of the original. Returns the place after its end. */
static const uint8_t *decode(uint8_t page, const uint8_t *s)
{
    uint8_t c;

    if (page)
        orig_map(page);
    while ((c = *s++) != 0) {
        if (c & 0x80) {
            if (c >= 0xE0) {
                const uint8_t *name;
                orig_map(PAGE_ORIG_5);
                name = ORIG(NAME_LOW | *ORIG(NAME_LOW + (c & 0x1F)));
                do {
                    c = *name++;
                    if (count != LONGEST)
                        letters[count++] = c & 0x7F;
                } while (!(c & 0x80));
            } else {
                orig_map(PAGE_ORIG_4);
                decode(PAGE_ORIG_4, ORIG(word_at[c & 0x7F]));
            }
            if (page)
                orig_map(page);
        } else if (count != LONGEST)
            letters[count++] = c;
    }
    return s;
}

uint8_t name_read(uint8_t island) FASTCALL
{
    static uint8_t code[2];

    code[0] = 0xE0 | island;
    count = 0;
    decode(0, code);
    letters[count] = 0;
    return count;
}

static void text_read(uint8_t page, uint16_t at)
{
    const uint8_t *s;

    if (!page)
        return;                 /* the name of name_read */
    count = 0;
    orig_map(page);
    s = ORIG(at);
    text_next = at + (uint16_t)(decode(page, s) - s);
    letters[count] = 0;
}

/* The number of a letter in the small font. */
static uint8_t small_letter(uint8_t c)
{
    if (c >= 'A')
        return c == 0x7F ? 42 : c - 'A' + 10;
    if (c >= '0' && c <= '9')
        return c - '0';
    switch (c) {
    case '+': return 37;
    case '-': return 38;
    case ':': return 39;
    case ',': return 40;
    case '%': return 41;
    }
    return 36;
}

static void small_put(uint8_t x, uint8_t y)
{
    const uint8_t *s = letters;
    const uint8_t *font;

    SEEN(0, x, y);
    orig_map(PAGE_ORIG_5);
    font = ORIG(FONT_SMALL);
    cell_y = y;
    cell_w = 6;
    cell_h = 5;
    cell_step = 1;
    cell_ink = ink;
    cell_paper = paper;
    for (; *s; s++, x += 6) {
        if (*s == ' ' && paper == CLEAR)
            continue;
        cell_x = x;
        cell_from = font + 5 * small_letter(*s);
        cell_put();
    }
    text_x = x;
}

void text(uint8_t page, uint16_t at, uint8_t x, uint8_t y) CALLEE
{
    text_read(page, at);
    small_put(x, y);
}

void text_own(const char *s, uint8_t x, uint8_t y) CALLEE
{
    count = 0;
    decode(0, (const uint8_t *)s);
    letters[count] = 0;
    small_put(x, y);
}

/* cell[], w pixels wide and h high, at a place that can be partly outside the window. */
static void window_cell(int16_t x, int16_t y, uint8_t w, uint8_t h)
{
    uint8_t i, cut;

    if (x <= LEFT - 8 || x >= RIGHT || y <= TOP - 14 || y >= BOTTOM)
        return;
    cell_from = cell;
    if (y < TOP) {
        cut = (uint8_t)(TOP - y);
        if (cut >= h)
            return;
        cell_from += cut;
        h -= cut;
        y = TOP;
    }
    if ((uint8_t)y + h > BOTTOM)
        h = BOTTOM - (uint8_t)y;
    if (x < LEFT) {
        cut = (uint8_t)(LEFT - x);
        if (cut >= w)
            return;
        for (i = 0; i != 14; i++)
            cell[i] <<= cut;
        w -= cut;
        x = LEFT;
    }
    if ((uint8_t)x + w > RIGHT)
        w = RIGHT - (uint8_t)x;
    cell_x = (uint8_t)x;
    cell_y = (uint8_t)y;
    cell_w = w;
    cell_h = h;
    cell_step = 1;
    cell_ink = ink;
    cell_paper = paper;
    cell_put();
}

void window_bits(int16_t x, int16_t y, uint8_t w, uint8_t h, const uint8_t *from, uint8_t on) CALLEE
{
    uint8_t i, old_ink = ink, old_paper = paper;

    for (i = 0; i != h; i++)
        cell[i] = from[i];
    ink = on;
    paper = CLEAR;
    window_cell(x, y, w, h);
    ink = old_ink;
    paper = old_paper;
}

/* 0 to 25, and 26 for a space. */
#define LETTER(c) ((c) == ' ' ? 26 : (uint8_t)((c) - 'A'))

void text_tiny(uint8_t page, uint16_t at, int16_t x, int16_t y) CALLEE
{
    const uint8_t *s = letters;
    const uint8_t *from;
    uint8_t i, n;

    text_read(page, at);
    SEEN(1, x, y);
    orig_map(PAGE_ORIG_4);
    for (; *s; s++, x += 4) {
        n = LETTER(*s);
        from = ORIG(FONT_TINY) + 5 * (n >> 1);
        for (i = 0; i != 5; i++)
            cell[i] = n & 1 ? from[i] << 4 : from[i];
        window_cell(x, y, 4, 5);
    }
}

void text_tall(uint8_t page, uint16_t at, int16_t x, int16_t y) CALLEE
{
    const uint8_t *s = letters;
    const uint8_t *from;
    uint8_t i;

    text_read(page, at);
    SEEN(2, x, y);
    orig_map(PAGE_ORIG_4);
    for (; *s; s++, x += 8) {
        from = ORIG(FONT_TALL) + 7 * LETTER(*s);
        for (i = 0; i != 7; i++)
            cell[i] = from[i];
        window_cell(x, y, 8, 7);
    }
}

/* Each of 4 pixels two times. */
static const uint8_t twice[16] = {
    0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F, 0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
};

void text_double(uint8_t page, uint16_t at, int16_t x, int16_t y) CALLEE
{
    const uint8_t *s = letters;
    const uint8_t *from;
    uint8_t i, half;

    text_read(page, at);
    SEEN(3, x, y);
    orig_map(PAGE_ORIG_4);
    for (; *s; s++)
        for (half = 0; half != 2; half++, x += 8) {
            from = ORIG(FONT_TALL) + 7 * LETTER(*s);
            for (i = 0; i != 14; i += 2) {
                cell[i] = twice[half ? *from & 15 : *from >> 4];
                cell[i + 1] = cell[i];
                from++;
            }
            window_cell(x, y, 8, 14);
        }
}

void draw_start(void)
{
    picture = PICTURE_B;
    ink = 15;
    paper = 0;
}
