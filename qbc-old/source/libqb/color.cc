/**
 * color.cc - COLOR statement
 */

#include "libqb.h"

/* COLOR statement */
void QB_Color(int foreground, int background, int border) {
    /* If foreground is -1, preserve current */
    if (foreground == -1) {
        foreground = g_rt.text_foreground;
    }

    /* If background is -1, preserve current */
    if (background == -1) {
        background = g_rt.text_background;
    }

    /* If border is -1, preserve current */
    if (border == -1) {
        border = g_rt.text_border;
    }

    /* Call QB_TextSetColor with the values */
    QB_TextSetColor(foreground, background, border);
}
