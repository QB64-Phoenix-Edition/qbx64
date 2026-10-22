/**
 * line.cc - LINE statement
 */

#include "libqb.h"

/* LINE statement - draw line, box, or filled box */
void QB_Line(int x1, int y1, int x2, int y2, int color, int fill_mode, int step1, int step2) {
    /* Handle step flags for relative coordinates */
    if (step1) {
        x1 += g_rt.last_x;
        y1 += g_rt.last_y;
    }
    if (step2) {
        x2 += g_rt.last_x;
        y2 += g_rt.last_y;
    }

    /* Call appropriate drawing function based on fill_mode */
    switch (fill_mode) {
    case 0: /* No fill - just a line */
        QB_DrawLine(x1, y1, x2, y2, color);
        break;
    case 1: /* Box (outline) */
        QB_DrawBox(x1, y1, x2, y2, color);
        break;
    case 2: /* Filled box */
        QB_DrawFilledBox(x1, y1, x2, y2, color);
        break;
    default:
        /* Default to line if invalid fill_mode */
        QB_DrawLine(x1, y1, x2, y2, color);
        break;
    }

    /* Update last graphics position to the second point */
    g_rt.last_x = x2;
    g_rt.last_y = y2;
}
