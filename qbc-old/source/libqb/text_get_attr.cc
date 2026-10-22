/**
 * text_get_attr.cc - Get attribute from text buffer
 */

#include "libqb.h"

/* Get attribute from text buffer */
qb_byte QB_TextGetAttr(int x, int y) {
    if (!g_rt.text_attr_pages || x < 0 || y < 0 || x >= g_rt.text_width || y >= g_rt.text_height) {
        return 0;
    }
    return g_rt.text_attr_pages[g_rt.visible_text_page][y][x];
}
