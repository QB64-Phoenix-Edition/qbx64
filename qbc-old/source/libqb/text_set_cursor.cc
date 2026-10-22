/**
 * text_set_cursor.cc - Set cursor position
 */

#include "libqb.h"

/* Set cursor position */
void QB_TextSetCursor(int x, int y) {
    if (x >= 0 && x < g_rt.text_width && y >= 0 && y < g_rt.text_height) {
        g_rt.cursor_x = x;
        g_rt.cursor_y = y;
    }
}
