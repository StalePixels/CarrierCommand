/* The line drawings of the original, and filled faces between their points.
 *
 * A drawing is a count, then for each point its way from the point before it: dx, dy, or dx, 0x80, dy for a
 * move with the pen up. */
#include "pages/inside.h"

int16_t point_x[80], point_y[80];       /* in the window */
static uint8_t pen_up[80];
static uint8_t points;
int16_t face_x[20], face_y[20];

/* The first point is drawn from (x, y), so that is point 0. */
void shape_read(uint8_t page, uint16_t at, int16_t x, int16_t y)
{
    const uint8_t *s;
    uint8_t n, i;

    orig_map(page);
    s = ORIG(at);
    n = *s++;
    point_x[0] = x;
    point_y[0] = y;
    pen_up[0] = 1;
    for (i = 1; i <= n; i++) {
        x += (int8_t)*s++;
        pen_up[i] = *s == 0x80;
        if (pen_up[i])
            s++;
        y += (int8_t)*s++;
        point_x[i] = x;
        point_y[i] = y;
    }
    points = n + 1;
}

/* The lines to n points from the first one on. */
void shape_part(uint8_t first, uint8_t n, uint8_t colour)
{
    for (; n && first < points; n--, first++)
        if (!pen_up[first])
            window_line(W(point_x[first - 1], point_y[first - 1]), W(point_x[first], point_y[first]), colour);
}

void shape_lines(uint8_t colour)
{
    shape_part(1, points - 1, colour);
}

/* Fills the face with n corners, face_x and face_y, in any order of turn. Corners can be up to 60 pixels outside
 * the window. The lowest row is left to the line that goes over it. */
void face_fill(uint8_t n, uint8_t colour)
{
    static int16_t edge_x[20], edge_step[20];           /* in 128ths of a pixel */
    static uint8_t edge_from[20], edge_to[20];
    static int16_t cross[8];
    int16_t top, low, x, y0, y1, *at;
    uint8_t i, j, k, m, row, last, edges = 0;

    row = 95;
    last = 0;
    for (i = 0, j = n - 1; i != n; j = i, i++) {
        y0 = face_y[i];
        y1 = face_y[j];
        x = face_x[i];
        top = face_x[j];
        if (y0 > y1) {
            low = y0; y0 = y1; y1 = low;
            low = x; x = top; top = low;
        }
        if (y0 == y1 || y1 <= 0 || y0 > 95)
            continue;
        edge_x[edges] = x * 128 + 64;
        edge_step[edges] = x == top ? 0 : (int16_t)((top - x) * 128) / (y1 - y0);
        if (y0 < 0) {
            edge_x[edges] -= edge_step[edges] * y0;
            y0 = 0;
        }
        if (y1 > 96)
            y1 = 96;
        edge_from[edges] = (uint8_t)y0;
        edge_to[edges] = (uint8_t)y1;
        if (edge_from[edges] < row)
            row = edge_from[edges];
        if (edge_to[edges] > last)
            last = edge_to[edges];
        edges++;
    }
    for (; row < last; row++) {
        m = 0;
        for (i = 0; i != edges; i++) {
            if (row < edge_from[i] || row >= edge_to[i])
                continue;
            at = edge_x + i;
            x = *at;
            *at += edge_step[i];
            for (k = m; k && cross[k - 1] > x; k--)
                cross[k] = cross[k - 1];
            cross[k] = x;
            if (m != 7)
                m++;
        }
        for (k = 0; k + 1 < m; k += 2) {
            x = cross[k] >> 7;
            y1 = cross[k + 1] >> 7;
            if (x < 0)
                x = 0;
            if (y1 > 191)
                y1 = 191;
            if (x <= y1)
                box(P((uint8_t)x, row), (uint8_t)(y1 - x + 1), 1, colour);
        }
    }
}

void rect(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t colour)
{
    if (x < 0) {
        w += x;
        x = 0;
    }
    if (y < 0) {
        h += y;
        y = 0;
    }
    if (x + w > 192)
        w = 192 - x;
    if (y + h > 96)
        h = 96 - y;
    if (w > 0 && h > 0)
        box(P((uint8_t)x, (uint8_t)y), (uint8_t)w, (uint8_t)h, colour);
}

void face_edge(uint8_t n, uint8_t colour)
{
    uint8_t i, j = n - 1;

    for (i = 0; i != n; j = i, i++)
        window_line(W(face_x[j], face_y[j]), W(face_x[i], face_y[i]), colour);
}

/* A count, then the numbers of the points that are the corners. */
void shape_face(const uint8_t *corners, uint8_t colour)
{
    uint8_t n = *corners++, i;

    for (i = 0; i != n; i++, corners++) {
        face_x[i] = point_x[*corners];
        face_y[i] = point_y[*corners];
    }
    face_fill(n, colour);
}
