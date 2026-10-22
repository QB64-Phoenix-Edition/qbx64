/**
 * in_view.cc - Check if point is in viewport
 */

#include "libqb.h"

/* Check if point is in viewport */
bool QB_InView(int x, int y) {
    if (x < g_rt.viewport_xmin)
        return false;
    if (x > g_rt.viewport_xmax)
        return false;
    if (y < g_rt.viewport_ymin)
        return false;
    if (y > g_rt.viewport_ymax)
        return false;
    return true;
}
