/**
 * get_pixel.cc - Get the color of a pixel at the specified coordinates
 */

#include "libqb.h"

/* External palette data */
extern qb_byte runtime_palette[256][3];
extern qb_byte vga_palette[16][3];
extern bool using_256_color_mode;

/* Get the color of a pixel at the specified coordinates */
int QB_GetPixel(int x, int y) {
    if (!g_rt.graphics_buffer || x < 0 || y < 0 || x >= g_rt.width || y >= g_rt.height) {
        return -1;
    }

    int index = (y * g_rt.width + x);
    unsigned int pixel = g_rt.graphics_buffer[index];
    int r = (int)(pixel & 0xFF);
    int g = (int)((pixel >> 8) & 0xFF);
    int b = (int)((pixel >> 16) & 0xFF);

    /* Find closest VGA palette index */
    int best_idx = 0;
    double best_dist = 1e9;

    int max_color = using_256_color_mode ? 255 : 15;
    for (int i = 0; i <= max_color; i++) {
        const qb_byte *pal = using_256_color_mode ? runtime_palette[i] : vga_palette[i];
        double dr = (double)r - (double)pal[0];
        double dg = (double)g - (double)pal[1];
        double db = (double)b - (double)pal[2];
        double dist = dr * dr + dg * dg + db * db;
        if (dist < best_dist) {
            best_dist = dist;
            best_idx = i;
        }
    }

    return best_idx;
}
