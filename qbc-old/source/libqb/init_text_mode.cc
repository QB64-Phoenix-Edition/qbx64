/**
 * init_text_mode.cc - Initialize text mode
 */

#include "libqb.h"
#include <cstdio>
#include <cstdlib>

/* Initialize text mode */
void QB_InitTextMode() {
    g_rt.text_width = 80;
    g_rt.text_height = 25;

    /* Initialize multi-page text buffer support (allocate 4 pages for SCREEN 0) */
    g_rt.num_text_pages = 4;
    g_rt.max_text_pages = 4;
    g_rt.active_text_page = 0;
    g_rt.visible_text_page = 0;

    g_rt.text_buffer_pages = (char ***)malloc(g_rt.num_text_pages * sizeof(char **));
    g_rt.text_attr_pages = (qb_byte ***)malloc(g_rt.num_text_pages * sizeof(qb_byte **));

    if (!g_rt.text_buffer_pages || !g_rt.text_attr_pages) {
        fprintf(stderr, "Failed to allocate text buffer pages array\n");
        return;
    }

    for (int p = 0; p < g_rt.num_text_pages; p++) {
        g_rt.text_buffer_pages[p] = (char **)malloc(g_rt.text_height * sizeof(char *));
        g_rt.text_attr_pages[p] = (qb_byte **)malloc(g_rt.text_height * sizeof(qb_byte *));

        if (!g_rt.text_buffer_pages[p] || !g_rt.text_attr_pages[p]) {
            fprintf(stderr, "Failed to allocate text buffer page %d\n", p);
            return;
        }

        for (int i = 0; i < g_rt.text_height; i++) {
            g_rt.text_buffer_pages[p][i] = (char *)calloc(g_rt.text_width, sizeof(char));
            g_rt.text_attr_pages[p][i] = (qb_byte *)calloc(g_rt.text_width, sizeof(qb_byte));

            if (!g_rt.text_buffer_pages[p][i] || !g_rt.text_attr_pages[p][i]) {
                fprintf(stderr, "Failed to allocate text buffer row\n");
                return;
            }
        }
    }

    g_rt.cursor_x = 0;
    g_rt.cursor_y = 0;
    g_rt.text_foreground = 7; /* Light gray */
    g_rt.text_background = 0; /* Black */
    g_rt.text_border = 0;     /* Black */

    /* Initialize VIEW PRINT viewport to full screen */
    g_rt.viewport_top = 0;
    g_rt.viewport_bottom = g_rt.text_height - 1;
}
