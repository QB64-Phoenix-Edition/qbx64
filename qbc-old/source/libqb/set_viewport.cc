/**
 * set_viewport.cc - Set viewport
 */

#include "libqb.h"

/* Set viewport */
void QB_SetViewport(int x1, int y1, int x2, int y2, int screen_flag, int color, int border) {
    g_rt.viewport_xmin = x1;
    g_rt.viewport_ymin = y1;
    g_rt.viewport_xmax = x2;
    g_rt.viewport_ymax = y2;
    g_rt.viewport_width = x2 - x1 + 1;
    g_rt.viewport_height = y2 - y1 + 1;
    g_rt.view_screen_flag = screen_flag;
    g_rt.view_screen_count++;
}
