/**
 * circle.cc - CIRCLE statement
 */

#include "libqb.h"
#include <cmath>

/* CIRCLE statement - draw a circle with optional parameters */
void QB_Circle(int x, int y, int radius, int color, float start_angle, float end_angle, float aspect, int step) {
    /* If step flag is set, use last graphics position as base */
    if (step) {
        x += g_rt.last_x;
        y += g_rt.last_y;
    }

    /* Check if extended parameters are specified (use -1.0f as sentinel for "not specified") */
    if (start_angle >= 0.0f || end_angle >= 0.0f || aspect >= 0.0f) {
        /* Extended circle with angles/aspect */
        /* Provide defaults if not specified */
        float sa = (start_angle < 0.0f) ? 0.0f : start_angle;
        float ea = (end_angle < 0.0f) ? 2.0f * (float)M_PI : end_angle;
        float asp = (aspect < 0.0f) ? 1.0f : aspect;
        QB_DrawCircleEx(x, y, radius, color, sa, ea, asp);
    } else {
        /* Simple circle */
        QB_DrawCircle(x, y, radius, color);
    }

    /* Update last graphics position to center of circle */
    g_rt.last_x = x;
    g_rt.last_y = y;
}
