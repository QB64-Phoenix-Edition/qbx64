/**
 * reset_palette.cc - Reset palette to default
 */

#include "libqb.h"
#include <cstring>

/* External palette data */
extern qb_byte runtime_palette[256][3];
extern qb_byte vga_palette[16][3];
extern qb_byte vga_256_palette[256][3];
extern bool using_256_color_mode;

/* Reset palette to default */
void QB_ResetPalette() {
    if (using_256_color_mode) {
        memcpy(runtime_palette, vga_256_palette, sizeof(runtime_palette));
    } else {
        /* Reset to 16-color VGA palette */
        for (int i = 0; i < 16; i++) {
            runtime_palette[i][0] = vga_palette[i][0];
            runtime_palette[i][1] = vga_palette[i][1];
            runtime_palette[i][2] = vga_palette[i][2];
        }
    }
}
