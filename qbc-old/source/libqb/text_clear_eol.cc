/**
 * text_clear_eol.cc - Clear text to end of line
 */

#include "libqb.h"

/* Clear text to end of line */
void QB_TextClearEOL(int x, int y) {
    if (!g_rt.text_buffer_pages || !g_rt.text_attr_pages || x < 0 || y < 0 || x >= g_rt.text_width || y >= g_rt.text_height) {
        return;
    }

    for (int i = x; i < g_rt.text_width; i++) {
        g_rt.text_buffer_pages[g_rt.active_text_page][y][i] = ' ';
        g_rt.text_attr_pages[g_rt.active_text_page][y][i] = g_rt.text_foreground | (g_rt.text_background << 4);
    }
}
