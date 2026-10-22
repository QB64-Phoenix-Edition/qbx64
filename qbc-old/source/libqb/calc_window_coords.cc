/**
 * calc_window_coords.cc - Calculate window coordinates
 */

#include "libqb.h"

/* Calculate window coordinates */
void QB_CalcWindowCoords(void) {
    if (g_rt.window_xmax == g_rt.window_xmin) {
        g_rt.window_xdif = 0.0;
    } else {
        g_rt.window_xdif = (double)g_rt.viewport_xdif / (g_rt.window_xmax - g_rt.window_xmin);
    }

    if (g_rt.window_ymax == g_rt.window_ymin) {
        g_rt.window_ydif = 0.0;
    } else {
        g_rt.window_ydif = (double)g_rt.viewport_ydif / (g_rt.window_ymax - g_rt.window_ymin);
    }

    g_rt.window_xdisp = g_rt.window_xmin * g_rt.window_xdif - g_rt.viewport_xmin;
    g_rt.window_ydisp = g_rt.window_ymin * g_rt.window_ydif - g_rt.viewport_ymin;
}
