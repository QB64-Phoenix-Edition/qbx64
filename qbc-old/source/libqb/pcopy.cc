/**
 * pcopy.cc - QB_PCopy statement
 */

#include "libqb.h"
#include <string.h>

/* QB_PCopy - Copy screen pages
 * source_page: Source video page number
 * dest_page: Destination video page number
 * Note: For SCREEN 0 text mode, this copies text buffer pages
 */
void QB_PCopy(qb_int64 source_page, qb_int64 dest_page) {
    /* Validate page numbers */
    int src = (int)source_page;
    int dst = (int)dest_page;

    if (src < 0 || src >= g_rt.num_text_pages || dst < 0 || dst >= g_rt.num_text_pages) {
        return; /* Invalid page numbers */
    }

    if (!g_rt.text_buffer_pages || !g_rt.text_attr_pages) {
        return; /* Text buffers not initialized */
    }

    if (!g_rt.text_buffer_pages[src] || !g_rt.text_buffer_pages[dst] || !g_rt.text_attr_pages[src] || !g_rt.text_attr_pages[dst]) {
        return; /* Pages not allocated */
    }

    /* Copy text buffer from source to destination */
    for (int y = 0; y < g_rt.text_height; y++) {
        memcpy(g_rt.text_buffer_pages[dst][y], g_rt.text_buffer_pages[src][y], g_rt.text_width);
        memcpy(g_rt.text_attr_pages[dst][y], g_rt.text_attr_pages[src][y], g_rt.text_width);
    }
}
