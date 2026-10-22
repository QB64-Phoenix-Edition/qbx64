/**
 * text_put_char.cc - Put character in text buffer
 */

#include "libqb.h"

/* Put character in text buffer */
void QB_TextPutChar(int x, int y, char ch, qb_byte attr) {
    if (!g_rt.text_buffer_pages || !g_rt.text_attr_pages || x < 0 || y < 0 || x >= g_rt.text_width || y >= g_rt.text_height) {
        return;
    }

    g_rt.text_buffer_pages[g_rt.active_text_page][y][x] = ch;
    g_rt.text_attr_pages[g_rt.active_text_page][y][x] = attr;
}
