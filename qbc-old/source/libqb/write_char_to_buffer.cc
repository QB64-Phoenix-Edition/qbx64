/**
 * write_char_to_buffer.cc - Helper function to write character to text buffer
 */

#include "libqb.h"
#include <cstring>

/* Helper function to write character to text buffer */
void write_char_to_buffer(char ch, qb_byte attr) {
    if (!g_rt.text_buffer_pages[g_rt.active_text_page] || !g_rt.text_attr_pages[g_rt.active_text_page]) {
        return;
    }

    /* Handle newline */
    if (ch == '\n') {
        g_rt.cursor_x = 0;
        g_rt.cursor_y++;
        if (g_rt.cursor_y >= g_rt.text_height) {
            /* Scroll buffer up */
            for (int y = 0; y < g_rt.text_height - 1; y++) {
                memcpy(g_rt.text_buffer_pages[g_rt.active_text_page][y], g_rt.text_buffer_pages[g_rt.active_text_page][y + 1], g_rt.text_width);
                memcpy(g_rt.text_attr_pages[g_rt.active_text_page][y], g_rt.text_attr_pages[g_rt.active_text_page][y + 1], g_rt.text_width);
            }
            /* Clear last line */
            memset(g_rt.text_buffer_pages[g_rt.active_text_page][g_rt.text_height - 1], ' ', g_rt.text_width);
            memset(g_rt.text_attr_pages[g_rt.active_text_page][g_rt.text_height - 1], attr, g_rt.text_width);
            g_rt.cursor_y = g_rt.text_height - 1;
        }
        return;
    }

    /* Handle carriage return */
    if (ch == '\r') {
        g_rt.cursor_x = 0;
        return;
    }

    /* Check bounds */
    if (g_rt.cursor_x >= g_rt.text_width) {
        g_rt.cursor_x = 0;
        g_rt.cursor_y++;
        if (g_rt.cursor_y >= g_rt.text_height) {
            /* Scroll buffer up */
            for (int y = 0; y < g_rt.text_height - 1; y++) {
                memcpy(g_rt.text_buffer_pages[g_rt.active_text_page][y], g_rt.text_buffer_pages[g_rt.active_text_page][y + 1], g_rt.text_width);
                memcpy(g_rt.text_attr_pages[g_rt.active_text_page][y], g_rt.text_attr_pages[g_rt.active_text_page][y + 1], g_rt.text_width);
            }
            /* Clear last line */
            memset(g_rt.text_buffer_pages[g_rt.active_text_page][g_rt.text_height - 1], ' ', g_rt.text_width);
            memset(g_rt.text_attr_pages[g_rt.active_text_page][g_rt.text_height - 1], attr, g_rt.text_width);
            g_rt.cursor_y = g_rt.text_height - 1;
        }
    }

    /* Write character */
    g_rt.text_buffer_pages[g_rt.active_text_page][g_rt.cursor_y][g_rt.cursor_x] = ch;
    g_rt.text_attr_pages[g_rt.active_text_page][g_rt.cursor_y][g_rt.cursor_x] = attr;
    g_rt.cursor_x++;
}
