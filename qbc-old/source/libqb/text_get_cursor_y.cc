/**
 * text_get_cursor_y.cc - Get cursor Y position
 */

#include "libqb.h"

/* Get cursor Y position */
int QB_TextGetCursorY(void) {
    return g_rt.cursor_y;
}
