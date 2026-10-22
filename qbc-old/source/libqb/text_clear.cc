/**
 * text_clear.cc - Clear text buffer
 */

#include "libqb.h"
#include <cstring>

/* Clear text buffer */
void QB_TextClear() {
    if (!g_rt.text_buffer_pages || !g_rt.text_attr_pages) {
        return;
    }

    for (int y = 0; y < g_rt.text_height; y++) {
        memset(g_rt.text_buffer_pages[g_rt.active_text_page][y], ' ', g_rt.text_width);
        memset(g_rt.text_attr_pages[g_rt.active_text_page][y], g_rt.text_foreground | (g_rt.text_background << 4), g_rt.text_width);
    }

    g_rt.cursor_x = 0;
    g_rt.cursor_y = 0;
}
