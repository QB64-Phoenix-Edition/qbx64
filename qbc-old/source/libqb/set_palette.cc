/**
 * set_palette.cc - Set palette entry
 */

#include "libqb.h"

/* External palette data */
extern qb_byte runtime_palette[256][3];

/* Set palette entry */
void QB_SetPalette(int index, int r, int g, int b) {
    /* Set palette entry for VGA modes */
    if (index < 0 || index > 255) {
        return; /* Invalid index */
    }

    /* Clamp RGB values to valid VGA range (0-63) */
    if (r < 0)
        r = 0;
    if (r > 63)
        r = 63;
    if (g < 0)
        g = 0;
    if (g > 63)
        g = 63;
    if (b < 0)
        b = 0;
    if (b > 63)
        b = 63;

    /* Update runtime palette */
    runtime_palette[index][0] = (qb_byte)r;
    runtime_palette[index][1] = (qb_byte)g;
    runtime_palette[index][2] = (qb_byte)b;
}
