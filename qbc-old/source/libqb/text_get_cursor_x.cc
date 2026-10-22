/**
 * text_get_cursor_x.cc - Get cursor X position
 */

#include "libqb.h"

/* Get cursor X position */
int QB_TextGetCursorX(void) {
    return g_rt.cursor_x;
}
