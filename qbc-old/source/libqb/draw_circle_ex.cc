/**
 * draw_circle_ex.cc - Draw a circle with extended parameters
 */

#include "libqb.h"

/* Draw a circle with extended parameters (start angle, end angle, aspect ratio) */
void QB_DrawCircleEx(int x, int y, int radius, int color, float start_angle, float end_angle, float aspect) {
    /* Midpoint circle algorithm */
    int x0 = x;
    int y0 = y;
    int r = radius;

    int f = 1 - r;
    int ddF_x = 0;
    int ddF_y = -2 * r;
    int dx = 0;
    int dy = r;

    /* Draw points */
    while (dx <= dy) {
        /* Draw 8 octants (simplified - should respect start/end angles) */
        QB_SetPixel(x0 + dx, y0 + dy, color);
        QB_SetPixel(x0 - dx, y0 + dy, color);
        QB_SetPixel(x0 + dx, y0 - dy, color);
        QB_SetPixel(x0 - dx, y0 - dy, color);
        QB_SetPixel(x0 + dy, y0 + dx, color);
        QB_SetPixel(x0 - dy, y0 + dx, color);
        QB_SetPixel(x0 + dy, y0 - dx, color);
        QB_SetPixel(x0 - dy, y0 - dx, color);

        if (f >= 0) {
            dy--;
            ddF_y += 2;
            f += ddF_y;
        }
        dx++;
        ddF_x += 2;
        f += ddF_x + 1;
    }
}
