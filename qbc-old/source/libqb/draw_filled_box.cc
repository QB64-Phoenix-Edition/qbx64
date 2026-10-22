/**
 * draw_filled_box.cc - Draw a filled box (rectangle)
 */

#include "libqb.h"

/* Draw a filled box (rectangle) */
void QB_DrawFilledBox(int x1, int y1, int x2, int y2, int color) {
    /* Ensure x1,y1 are top-left and x2,y2 are bottom-right */
    if (x1 > x2) {
        int temp = x1;
        x1 = x2;
        x2 = temp;
    }
    if (y1 > y2) {
        int temp = y1;
        y1 = y2;
        y2 = temp;
    }

    /* Draw horizontal lines */
    for (int y = y1; y <= y2; y++) {
        QB_DrawLine(x1, y, x2, y, color);
    }
}
