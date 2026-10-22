/**
 * graphics_globals.cc - Static graphics variables and helper functions
 */

#include "libqb.h"

/* External palette data from runtime.c */
extern qb_byte runtime_palette[256][3];
extern qb_byte vga_palette[16][3];
extern qb_byte vga_256_palette[256][3];
extern bool using_256_color_mode;

/* raylib texture for graphics buffer display */
Texture2D g_rt_texture = {};
Image g_rt_image = {};
bool g_texture_initialized = false;

/* Font texture atlas for pre-rendered glyphs */
Texture2D g_font_atlas = {};
bool g_font_atlas_initialized = false;
Rectangle g_font_glyph_rects[3][256]; /* Glyph rectangles for 3 fonts (8x8, 8x14, 8x16) */

/* Helper function to convert VGA color index to raylib Color */
Color vga_color_to_raylib(int color_index) {
    if (color_index < 0)
        color_index = 0;
    int max_color = using_256_color_mode ? 255 : 15;
    if (color_index > max_color)
        color_index = max_color;

    if (using_256_color_mode) {
        return (Color){runtime_palette[color_index][0], runtime_palette[color_index][1], runtime_palette[color_index][2], 255};
    } else {
        return (Color){vga_palette[color_index][0], vga_palette[color_index][1], vga_palette[color_index][2], 255};
    }
}

/* Helper function to get color from 32-bit pixel value */
Color pixel_to_color(unsigned int pixel) {
    return (Color){(qb_byte)(pixel & 0xFF), (qb_byte)((pixel >> 8) & 0xFF), (qb_byte)((pixel >> 16) & 0xFF), (qb_byte)((pixel >> 24) & 0xFF)};
}

/* Helper function to set a pixel with VGA color in 32-bit format */
void set_vga_pixel(int x, int y, int color_index) {
    if (!g_rt.graphics_buffer || x < 0 || y < 0 || x >= g_rt.width || y >= g_rt.height) {
        return;
    }

    /* Clamp color index to valid range based on mode */
    int max_color = using_256_color_mode ? 255 : 15;
    if (color_index < 0)
        color_index = 0;
    if (color_index > max_color)
        color_index = max_color;

    int index = (y * g_rt.width + x);

    /* Use runtime palette if in 256-color mode, otherwise use standard VGA palette */
    if (using_256_color_mode) {
        g_rt.graphics_buffer[index] = (unsigned int)runtime_palette[color_index][0] | ((unsigned int)runtime_palette[color_index][1] << 8) |
                                      ((unsigned int)runtime_palette[color_index][2] << 16) | (0xFFu << 24);
    } else {
        g_rt.graphics_buffer[index] = (unsigned int)vga_palette[color_index][0] | ((unsigned int)vga_palette[color_index][1] << 8) |
                                      ((unsigned int)vga_palette[color_index][2] << 16) | (0xFFu << 24);
    }
}

/* Initialize font texture atlas for all three VGA fonts */
void init_font_atlas() {
    if (g_font_atlas_initialized)
        return;

    /* Create atlas image: 256 chars * 8 width = 2048 pixels wide, max height 16 * 3 = 48 pixels tall */
    int atlas_width = 256 * 8;
    int atlas_height = 16 * 3;
    Image atlas = GenImageColor(atlas_width, atlas_height, BLACK);

    /* Pre-render 8x8 font (first row) */
    for (int i = 0; i < 256; i++) {
        const unsigned char *glyph = &vga8x8[i * 8];
        for (int py = 0; py < 8; py++) {
            unsigned char row = glyph[py];
            for (int px = 0; px < 8; px++) {
                if (row & (0x80 >> px)) {
                    ImageDrawPixel(&atlas, i * 8 + px, py, WHITE);
                }
            }
        }
        g_font_glyph_rects[0][i] = (Rectangle){(float)(i * 8), 0.0f, 8.0f, 8.0f};
    }

    /* Pre-render 8x14 font (second row) */
    for (int i = 0; i < 256; i++) {
        const unsigned char *glyph = &vga8x14[i * 14];
        for (int py = 0; py < 14; py++) {
            unsigned char row = glyph[py];
            for (int px = 0; px < 8; px++) {
                if (row & (0x80 >> px)) {
                    ImageDrawPixel(&atlas, i * 8 + px, 16 + py, WHITE);
                }
            }
        }
        g_font_glyph_rects[1][i] = (Rectangle){(float)(i * 8), 16.0f, 8.0f, 14.0f};
    }

    /* Pre-render 8x16 font (third row) */
    for (int i = 0; i < 256; i++) {
        const unsigned char *glyph = &vga8x16[i * 16];
        for (int py = 0; py < 16; py++) {
            unsigned char row = glyph[py];
            for (int px = 0; px < 8; px++) {
                if (row & (0x80 >> px)) {
                    ImageDrawPixel(&atlas, i * 8 + px, 32 + py, WHITE);
                }
            }
        }
        g_font_glyph_rects[2][i] = (Rectangle){(float)(i * 8), 32.0f, 8.0f, 16.0f};
    }

    g_font_atlas = LoadTextureFromImage(atlas);
    UnloadImage(atlas);
    g_font_atlas_initialized = true;
}
