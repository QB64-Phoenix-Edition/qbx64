/**
 * pset.cc - PSET statement
 */

#include "libqb.h"

/* PSET statement - set a pixel at specified coordinates */
void QB_PSet(int x, int y, int color, int step) {
    /* If step flag is set, use last graphics position as base */
    if (step) {
        x += g_rt.last_x;
        y += g_rt.last_y;
    }

    /* Call QB_SetPixel to actually set the pixel */
    QB_SetPixel(x, y, color);
}
