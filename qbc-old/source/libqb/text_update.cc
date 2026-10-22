/**
 * text_update.cc - Update text display
 */

#include "libqb.h"

/* External graphics globals */
extern Texture2D g_font_atlas;
extern bool g_font_atlas_initialized;
extern Rectangle g_font_glyph_rects[3][256];

/* External helper functions */
extern Color vga_color_to_raylib(int color_index);
extern void init_font_atlas();

/* Update text display */
void QB_TextUpdate(void) {
    if (!g_rt.text_buffer_pages || !g_rt.text_attr_pages) {
        return;
    }

    /* Select VGA font based on screen mode */
    int font_index = 2; /* Default to 8x16 */
    int fontWidth = 8;
    int fontHeight = 16;

    if (g_rt.screen_mode == 0) {
        /* Text mode - use 8x16 font */
        font_index = 2;
    } else if (g_rt.screen_mode == 1) {
        /* 320x200 graphics - use 8x8 font */
        font_index = 0;
        fontHeight = 8;
    } else if (g_rt.screen_mode >= 7 && g_rt.screen_mode <= 10) {
        /* EGA modes - use 8x14 font */
        font_index = 1;
        fontHeight = 14;
    } else {
        /* VGA modes - use 8x16 font */
        font_index = 2;
        fontHeight = 16;
    }

    BeginDrawing();
    ClearBackground(BLACK);

    /* Initialize font atlas on first use */
    if (!g_font_atlas_initialized) {
        init_font_atlas();
    }

    /* Render each character from the text buffer using texture atlas */
    for (int y = 0; y < g_rt.text_height; y++) {
        int row_x = 0;
        for (int x = 0; x < g_rt.text_width; x++) {
            char ch = g_rt.text_buffer_pages[g_rt.visible_text_page][y][x];
            qb_byte attr = g_rt.text_attr_pages[g_rt.visible_text_page][y][x];
            int fg = attr & 0x0F;
            int bg = (attr >> 4) & 0x0F;

            /* Map VGA foreground colors to raylib colors */
            int max_pal = 15;
            if (fg < 0)
                fg = 0;
            if (fg > max_pal)
                fg = max_pal;

            /* Map background */
            if (bg < 0)
                bg = 0;
            if (bg > max_pal)
                bg = max_pal;

            Color textColor = vga_color_to_raylib(fg);
            Color bgColor = vga_color_to_raylib(bg);

            /* Draw background cell */
            DrawRectangle(row_x, y * fontHeight, fontWidth, fontHeight, bgColor);

            /* Draw character using texture atlas */
            unsigned char char_data = (unsigned char)ch;
            Rectangle src_rect = g_font_glyph_rects[font_index][char_data];
            Vector2 position = {(float)row_x, (float)(y * fontHeight)};
            DrawTextureRec(g_font_atlas, src_rect, position, textColor);

            row_x += fontWidth;
        }
    }

    /* Draw cursor at current position */
    int cursor_px = g_rt.cursor_x * fontWidth;
    int cursor_py = g_rt.cursor_y * fontHeight;
    Color cursorColor = WHITE;
    /* Draw cursor as inverted block at bottom of character cell */
    DrawRectangle(cursor_px, cursor_py + fontHeight - 2, fontWidth, 2, cursorColor);

    EndDrawing();
}
