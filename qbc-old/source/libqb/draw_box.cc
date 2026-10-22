/**
 * draw_box.cc - Draw a box (rectangle outline)
 */

#include "libqb.h"

/* Draw a box (rectangle outline) */
void QB_DrawBox(int x1, int y1, int x2, int y2, int color) {
    QB_DrawLine(x1, y1, x2, y1, color); /* Top */
    QB_DrawLine(x2, y1, x2, y2, color); /* Right */
    QB_DrawLine(x2, y2, x1, y2, color); /* Bottom */
    QB_DrawLine(x1, y2, x1, y1, color); /* Left */
}
