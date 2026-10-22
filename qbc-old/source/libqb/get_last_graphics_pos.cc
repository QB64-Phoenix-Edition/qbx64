/**
 * get_last_graphics_pos.cc - Get last graphics position
 */

#include "libqb.h"

/* Get last graphics position */
void QB_GetLastGraphicsPos(int *x, int *y) {
    *x = g_rt.last_x;
    *y = g_rt.last_y;
}
