/* What lies over the world: the sights, the magnification, the doors of the Walrus dock. */
#include "pages/inside.h"

#define WORLD_READY U8(0xB757)

/* Four corners of a square, with its left top corner at (x, y) and arms of `arm` pixels. */
static void corners(int16_t x, int16_t y, uint8_t size, uint8_t arm, uint8_t colour)
{
    int16_t right = x + size - arm, low = y + size - arm;

    rect(x, y, arm, 1, colour);
    rect(right, y, arm, 1, colour);
    rect(x, y + size - 1, arm, 1, colour);
    rect(right, y + size - 1, arm, 1, colour);
    rect(x, y, 1, arm, colour);
    rect(x + size - 1, y, 1, arm, colour);
    rect(x, low, 1, arm, colour);
    rect(x + size - 1, low, 1, arm, colour);
}

static void magnification(void)
{
    static char digit[2];

    box(P(6, 6), 99, 9, BACK);
    frame(P(6, 6), 99, 9, EDGE);
    ink = PALE;
    paper = CLEAR;
    text(PAGE_ORIG_2, 0xAD5A, P(8, 8));
    /* The text ends with a digit, and the right one goes over it. */
    digit[0] = '0' + (1 << MAGNIFICATION);
    ink = AMBER;
    paper = BACK;
    text_own(digit, text_x - 6, 16 + 8);
}

/* A door: the ground from the window's edge, the frame, then the drawing over it. The frame's outer edge is at x,
 * and 3 pixels further is its rim. way: 1 the left door, -1 the right one. */
static void door(uint16_t drawing, int16_t x, int8_t way, uint8_t width)
{
    if (way > 0) {
        rect(0, 0, width, 96, STEEL_DARK);
        rect(0, 2, x + 4, 92, STEEL_LIGHT);
        rect(0, 4, x, 88, STEEL_DARK);
    } else {
        rect(192 - width, 0, width, 96, STEEL_DARK);
        rect(x - 3, 2, 195 - x, 92, STEEL_LIGHT);
        rect(x + 1, 4, 191 - x, 88, STEEL_DARK);
    }
    shape_read(PAGE_ORIG_3, drawing, x, 2);
    shape_lines(STEEL);
    shape_part(1, 12, BLACK);
}

static void dock_doors(void)
{
    const uint8_t *live = AT(LIVE);
    uint8_t n = DOCK_DOOR & 15;
    int16_t edge;

    if (live[26] >= 2 || !n)
        return;
    if (n > 12)
        n = 12;
    edge = 8 * n - 6;
    door(0xD82D, edge, 1, 8 * n);
    door(0xD850, 191 - edge, -1, 8 * n);
}

void over_1(void)
{
    uint8_t p = PAGE;

    if (!WORLD_READY || !(p == 5 || p == 10 || p == 15 || p == 18 || p == 20 || p == 23))
        return;
    corners(56, 8, 80, 8, GOOD);
    corners(SIGHT_X - 8, SIGHT_Y - 8, 16, 4, WHITE);
    if (p == 10)
        magnification();
    if (p == 15)
        dock_doors();
}

void page_1(void)
{
    switch (PAGE) {
    case 7: damage_make(); break;
    case 17: case 22: fitting_make(); break;
    default: map_make();
    }
}
