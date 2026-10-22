/**
 * reallocate_text_buffer.cc - Helper function to reallocate text buffers
 */

#include "libqb.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

/* Reallocate text buffers to new dimensions, preserving existing content */
void QB_ReallocateTextBuffer(int new_width, int new_height) {
    if (new_width < 40 || new_width > 255 || new_height < 25 || new_height > 60) {
        fprintf(stderr, "WIDTH error: Invalid dimensions %dx%d (valid: 40-255 width, 25-60 height)\n", new_width, new_height);
        return;
    }

    int old_width = g_rt.text_width;
    int old_height = g_rt.text_height;

    /* Reallocate each page */
    for (int p = 0; p < g_rt.num_text_pages; p++) {
        /* Reallocate rows */
        char **new_buffer = (char **)malloc(new_height * sizeof(char *));
        qb_byte **new_attr = (qb_byte **)malloc(new_height * sizeof(qb_byte *));

        if (!new_buffer || !new_attr) {
            fprintf(stderr, "Failed to allocate new text buffer page %d\n", p);
            free(new_buffer);
            free(new_attr);
            return;
        }

        /* Allocate rows and copy existing content */
        for (int i = 0; i < new_height; i++) {
            new_buffer[i] = (char *)calloc(new_width, sizeof(char));
            new_attr[i] = (qb_byte *)calloc(new_width, sizeof(qb_byte));

            if (!new_buffer[i] || !new_attr[i]) {
                fprintf(stderr, "Failed to allocate new text buffer row\n");
                /* Clean up allocated rows */
                for (int j = 0; j <= i; j++) {
                    free(new_buffer[j]);
                    free(new_attr[j]);
                }
                free(new_buffer);
                free(new_attr);
                return;
            }

            /* Copy existing content if within old bounds */
            if (i < old_height && g_rt.text_buffer_pages[p] && g_rt.text_buffer_pages[p][i]) {
                int copy_width = (new_width < old_width) ? new_width : old_width;
                memcpy(new_buffer[i], g_rt.text_buffer_pages[p][i], copy_width * sizeof(char));
                memcpy(new_attr[i], g_rt.text_attr_pages[p][i], copy_width * sizeof(qb_byte));
            }
        }

        /* Free old buffers */
        if (g_rt.text_buffer_pages[p]) {
            for (int i = 0; i < old_height; i++) {
                free(g_rt.text_buffer_pages[p][i]);
                free(g_rt.text_attr_pages[p][i]);
            }
            free(g_rt.text_buffer_pages[p]);
            free(g_rt.text_attr_pages[p]);
        }

        /* Assign new buffers */
        g_rt.text_buffer_pages[p] = new_buffer;
        g_rt.text_attr_pages[p] = new_attr;
    }

    /* Update dimensions */
    g_rt.text_width = new_width;
    g_rt.text_height = new_height;

    /* Update viewport to new dimensions */
    g_rt.viewport_top = 0;
    g_rt.viewport_bottom = new_height - 1;

    /* Ensure cursor is within new bounds */
    if (g_rt.cursor_x >= new_width) {
        g_rt.cursor_x = new_width - 1;
    }
    if (g_rt.cursor_y >= new_height) {
        g_rt.cursor_y = new_height - 1;
    }
}
