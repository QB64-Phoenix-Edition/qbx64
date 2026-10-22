/**
 * text_set_color.cc - Set text color
 */

#include "libqb.h"

/* Set text color */
void QB_TextSetColor(int foreground, int background, int border) {
    if (foreground >= 0) {
        if (foreground > 31)
            foreground = 31;
        g_rt.text_foreground = (qb_byte)foreground;
    }

    if (background >= 0) {
        if (background > 15)
            background = 15;
        g_rt.text_background = (qb_byte)background;
    }

    if (border >= 0) {
        if (border > 15)
            border = 15;
        g_rt.text_border = (qb_byte)border;
    }
}
