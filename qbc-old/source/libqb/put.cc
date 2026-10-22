/**
 * put.cc - PUT statement
 */

#include "libqb.h"

/* PUT statement - draw array to screen */
void QB_PUT(qb_int64 x, qb_int64 y, const std::string &array, const std::string &operation) {
    /* Find sprite by name */
    int slot = -1;
    for (int i = 0; i < g_rt.max_sprites; i++) {
        if (g_rt.sprites[i].in_use && g_rt.sprites[i].name == array) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        return; /* Sprite not found */
    }

    /* Copy sprite data to graphics buffer */
    for (int py = 0; py < g_rt.sprites[slot].height; py++) {
        for (int px = 0; px < g_rt.sprites[slot].width; px++) {
            int dst_x = (int)x + px;
            int dst_y = (int)y + py;

            if (dst_x >= 0 && dst_x < g_rt.width && dst_y >= 0 && dst_y < g_rt.height) {
                int src_idx = py * g_rt.sprites[slot].width + px;
                int dst_idx = dst_y * g_rt.width + dst_x;
                unsigned int src_pixel = ((unsigned int)g_rt.sprites[slot].data[src_idx * 3 + 0]) |
                                         (((unsigned int)g_rt.sprites[slot].data[src_idx * 3 + 1]) << 8) |
                                         (((unsigned int)g_rt.sprites[slot].data[src_idx * 3 + 2]) << 16) | (0xFFu << 24);
                unsigned int dst_pixel = g_rt.graphics_buffer[dst_idx];
                unsigned int result;

                /* Handle operation (PSET, PRESET, XOR, OR, AND) */
                if (operation == "XOR") {
                    result = dst_pixel ^ src_pixel;
                } else if (operation == "OR") {
                    result = dst_pixel | src_pixel;
                } else if (operation == "AND") {
                    result = dst_pixel & src_pixel;
                } else if (operation == "PRESET") {
                    /* Invert colors (simplified - just use background color) */
                    result = src_pixel;
                } else {
                    /* Default: PSET (overwrite) */
                    result = src_pixel;
                }
                g_rt.graphics_buffer[dst_idx] = result;
            }
        }
    }
}
