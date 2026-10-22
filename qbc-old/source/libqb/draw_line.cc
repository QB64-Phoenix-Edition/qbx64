/**
 * draw_line.cc - Draw a line between two points
 */

#include "libqb.h"
#include <cmath>

/* Draw a line between two points */
void QB_DrawLine(int x1, int y1, int x2, int y2, int color) {
    /* Bresenham's line algorithm */
    int dx = static_cast<int>(std::abs(x2 - x1));
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        QB_SetPixel(x1, y1, color);

        if (x1 == x2 && y1 == y2)
            break;

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}
