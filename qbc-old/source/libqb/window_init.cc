/**
 * window_init.cc - Window initialization
 */

#include "libqb.h"

/* Window initialization */
void QB_WindowInit() {
    g_rt.window_xmin = 0.0;
    g_rt.window_ymin = 0.0;
    g_rt.window_xmax = (double)g_rt.width;
    g_rt.window_ymax = (double)g_rt.height;
    g_rt.window_sw = 0;
}

/* Set window */
void QB_SetWindow(double x1, double y1, double x2, double y2, int screen_flag) {
    g_rt.window_xmin = x1;
    g_rt.window_ymin = y1;
    g_rt.window_xmax = x2;
    g_rt.window_ymax = y2;
    g_rt.window_sw = screen_flag;
    QB_CalcWindowCoords();
}
