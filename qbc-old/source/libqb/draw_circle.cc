/**
 * draw_circle.cc - Draw a circle
 */

#include "libqb.h"
#include <cmath>

/* Draw a circle */
void QB_DrawCircle(int x, int y, int radius, int color) {
    QB_DrawCircleEx(x, y, radius, color, 0.0f, 2.0f * static_cast<float>(M_PI), 1.0f);
}
