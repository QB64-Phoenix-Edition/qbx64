/**
 * set_pixel.cc - Set a pixel at the specified coordinates
 */

#include "libqb.h"

/* External palette data */
extern qb_byte runtime_palette[256][3];
extern qb_byte vga_palette[16][3];
extern bool using_256_color_mode;

/* Set a pixel at the specified coordinates */
void QB_SetPixel(int x, int y, int color) {
    /* Apply WINDOW coordinate transformation if active */
    if (g_rt.window_sw) {
        /* Transform logical coordinates to physical coordinates */
        double phys_x = QB_PMapLogicalToPhysicalX((double)x);
        double phys_y = QB_PMapLogicalToPhysicalY((double)y);
        x = (int)phys_x;
        y = (int)phys_y;
    }

    if (!g_rt.graphics_buffer || x < 0 || y < 0 || x >= g_rt.width || y >= g_rt.height) {
        return;
    }

    /* Clamp color index to valid range */
    if (color < 0)
        color = 0;
    int max_color = using_256_color_mode ? 255 : 15;
    if (color > max_color)
        color = max_color;

    int index = (y * g_rt.width + x);

    /* Use VGA palette */
    if (using_256_color_mode) {
        g_rt.graphics_buffer[index] = (unsigned int)runtime_palette[color][0] | ((unsigned int)runtime_palette[color][1] << 8) |
                                      ((unsigned int)runtime_palette[color][2] << 16) | (0xFFu << 24);
    } else {
        g_rt.graphics_buffer[index] =
            (unsigned int)vga_palette[color][0] | ((unsigned int)vga_palette[color][1] << 8) | ((unsigned int)vga_palette[color][2] << 16) | (0xFFu << 24);
    }

    /* Update last graphics position */
    g_rt.last_x = x;
    g_rt.last_y = y;
}
