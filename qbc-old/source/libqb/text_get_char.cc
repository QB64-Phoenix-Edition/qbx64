/**
 * text_get_char.cc - Get character from text buffer
 */

#include "libqb.h"

/* Get character from text buffer */
char QB_TextGetChar(int x, int y) {
    if (!g_rt.text_buffer_pages || x < 0 || y < 0 || x >= g_rt.text_width || y >= g_rt.text_height) {
        return ' ';
    }
    return g_rt.text_buffer_pages[g_rt.visible_text_page][y][x];
}
