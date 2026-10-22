/**
 * get.cc - GET statement
 */

#include "libqb.h"
#include <cstdlib>

/* GET statement - capture screen rectangle to array */
void QB_GET(qb_int64 x1, qb_int64 y1, qb_int64 x2, qb_int64 y2, const std::string &array) {
    /* Find free sprite slot */
    int slot = -1;
    for (int i = 0; i < g_rt.max_sprites; i++) {
        if (!g_rt.sprites[i].in_use) {
            slot = i;
            break;
        }
    }

    if (slot < 0) {
        return; /* No free slots */
    }

    /* Calculate sprite dimensions */
    int width = abs((int)(x2 - x1)) + 1;
    int height = abs((int)(y2 - y1)) + 1;

    /* Allocate sprite data */
    g_rt.sprites[slot].data = (qb_byte *)malloc(width * height * 3);
    if (!g_rt.sprites[slot].data) {
        return;
    }

    /* Copy pixel data from graphics buffer */
    int src_x = (x1 < x2) ? (int)x1 : (int)x2;
    int src_y = (y1 < y2) ? (int)y1 : (int)y2;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int src_idx = (src_y + y) * g_rt.width + (src_x + x);
            int dst_idx = y * width + x;
            unsigned int pixel = g_rt.graphics_buffer[src_idx];
            /* Store as individual bytes for backward compat with sprite format */
            ((qb_byte *)g_rt.sprites[slot].data)[dst_idx * 3 + 0] = (qb_byte)(pixel & 0xFF);
            ((qb_byte *)g_rt.sprites[slot].data)[dst_idx * 3 + 1] = (qb_byte)((pixel >> 8) & 0xFF);
            ((qb_byte *)g_rt.sprites[slot].data)[dst_idx * 3 + 2] = (qb_byte)((pixel >> 16) & 0xFF);
        }
    }

    g_rt.sprites[slot].name = array;
    g_rt.sprites[slot].x = src_x;
    g_rt.sprites[slot].y = src_y;
    g_rt.sprites[slot].width = width;
    g_rt.sprites[slot].height = height;
    g_rt.sprites[slot].in_use = true;
    g_rt.num_sprites++;
}
