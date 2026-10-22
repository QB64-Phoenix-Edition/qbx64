/**
 * viewprint.cc - QB_ViewPrint statement
 */

#include "libqb.h"

/* QB_ViewPrint - Set text viewport boundaries
 * top: Top row of viewport (1-based)
 * bottom: Bottom row of viewport (1-based)
 * Note: Sets the scroll region for text output
 */
void QB_ViewPrint(qb_int64 top, qb_int64 bottom) {
    /* Convert from 1-based QBASIC to 0-based internal */
    int t = (int)top - 1;
    int b = (int)bottom - 1;

    /* Bounds checking */
    if (t < 0)
        t = 0;
    if (b >= g_rt.text_height)
        b = g_rt.text_height - 1;
    if (t >= b) {
        /* Invalid range, reset to full screen */
        t = 0;
        b = g_rt.text_height - 1;
    }

    /* Set viewport boundaries */
    g_rt.viewport_top = t;
    g_rt.viewport_bottom = b;
}
