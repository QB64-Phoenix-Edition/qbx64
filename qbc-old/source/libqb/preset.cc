/**
 * preset.cc - PRESET statement
 */

#include "libqb.h"

/* PRESET statement - set a pixel with background color or specified color */
void QB_PReset(int x, int y, int color, int step) {
    /* If color is -1, use background color */
    if (color == -1) {
        color = g_rt.text_background;
    }

    /* Call QB_PSet with the resolved color */
    QB_PSet(x, y, color, step);
}
