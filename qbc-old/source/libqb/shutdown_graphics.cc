/**
 * shutdown_graphics.cc - Shutdown graphics and free resources
 */

#include "libqb.h"
#include <cstdlib>

/* External graphics globals */
extern Texture2D g_rt_texture;
extern bool g_texture_initialized;
extern Texture2D g_font_atlas;
extern bool g_font_atlas_initialized;

/* Shutdown graphics and free resources */
void QB_ShutdownGraphics() {
    /* Clear sprite buffers */
    QB_ClearSprites();

    /* Free sprite array */
    if (g_rt.sprites) {
        free(g_rt.sprites);
        g_rt.sprites = NULL;
    }

    /* Free video pages array */
    if (g_rt.video_pages) {
        for (int i = 0; i < g_rt.num_video_pages; i++) {
            if (g_rt.video_pages[i])
                free(g_rt.video_pages[i]);
        }
        free(g_rt.video_pages);
        g_rt.video_pages = NULL;
    }

    /* Free text mode buffers (multi-page support) */
    if (g_rt.text_buffer_pages) {
        for (int p = 0; p < g_rt.num_text_pages; p++) {
            if (g_rt.text_buffer_pages[p]) {
                for (int i = 0; i < g_rt.text_height; i++) {
                    if (g_rt.text_buffer_pages[p][i])
                        free(g_rt.text_buffer_pages[p][i]);
                }
                free(g_rt.text_buffer_pages[p]);
            }
        }
        free(g_rt.text_buffer_pages);
        g_rt.text_buffer_pages = NULL;
    }

    if (g_rt.text_attr_pages) {
        for (int p = 0; p < g_rt.num_text_pages; p++) {
            if (g_rt.text_attr_pages[p]) {
                for (int i = 0; i < g_rt.text_height; i++) {
                    if (g_rt.text_attr_pages[p][i])
                        free(g_rt.text_attr_pages[p][i]);
                }
                free(g_rt.text_attr_pages[p]);
            }
        }
        free(g_rt.text_attr_pages);
        g_rt.text_attr_pages = NULL;
    }

    if (g_rt.graphics_buffer) {
        free(g_rt.graphics_buffer);
        g_rt.graphics_buffer = NULL;
    }

    /* Unload raylib texture */
    if (g_texture_initialized) {
        UnloadTexture(g_rt_texture);
        g_rt_texture = (Texture2D){};
        g_texture_initialized = false;
    }

    /* Unload font atlas */
    if (g_font_atlas_initialized) {
        UnloadTexture(g_font_atlas);
        g_font_atlas = (Texture2D){};
        g_font_atlas_initialized = false;
    }
}
