/**
 * init_graphics.cc - Initialize graphics with specified mode
 */

#include "libqb.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

/* External graphics globals */
extern Texture2D g_rt_texture;
extern Image g_rt_image;
extern bool g_texture_initialized;

/* Initialize graphics with specified mode */
int QB_InitGraphics(int mode) {
    /* Set screen dimensions based on mode */
    switch (mode) {
    case QB_SCREEN_TEXT_MODE:
        g_rt.width = 640;
        g_rt.height = 400;
        break;
    case QB_SCREEN_GRAPHICS_320x200:
        g_rt.width = 320;
        g_rt.height = 200;
        break;
    case QB_SCREEN_GRAPHICS_640x480:
    case QB_SCREEN_GRAPHICS_640x480_16:
    case QB_SCREEN_GRAPHICS_640x480_16C:
        g_rt.width = 640;
        g_rt.height = 480;
        break;
    case QB_SCREEN_GRAPHICS_320x200_256:
        g_rt.width = 320;
        g_rt.height = 200;
        break;
    default:
        fprintf(stderr, "Invalid screen mode: %d\n", mode);
        return -1;
    }

    g_rt.screen_mode = mode;

    /* Allocate graphics buffer (32-bit RGBA format for raylib) */
    size_t buffer_size = (size_t)g_rt.width * (size_t)g_rt.height * sizeof(unsigned int);
    g_rt.graphics_buffer = (unsigned int *)malloc(buffer_size);
    if (!g_rt.graphics_buffer) {
        fprintf(stderr, "Failed to allocate graphics buffer\n");
        return -1;
    }
    memset(g_rt.graphics_buffer, 0, buffer_size);

    /* Initialize video page system for PCOPY support (dynamically allocated) */
    g_rt.max_video_pages = 8;
    g_rt.num_video_pages = 1;
    g_rt.current_video_page = 0;
    g_rt.active_video_page = 0;

    g_rt.video_pages = (unsigned int **)calloc((size_t)g_rt.max_video_pages, sizeof(unsigned int *));
    if (!g_rt.video_pages) {
        fprintf(stderr, "Failed to allocate video pages array\n");
        free(g_rt.graphics_buffer);
        return -1;
    }

    g_rt.video_pages[0] = g_rt.graphics_buffer; /* Page 0 is the main buffer */
    for (int i = 1; i < g_rt.max_video_pages; i++) {
        g_rt.video_pages[i] = NULL; /* Other pages not allocated yet */
    }

    /* Create raylib image from buffer, then texture from image */
    g_rt_image.data = g_rt.graphics_buffer;
    g_rt_image.width = g_rt.width;
    g_rt_image.height = g_rt.height;
    g_rt_image.mipmaps = 1;
    g_rt_image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    g_rt_texture = LoadTextureFromImage(g_rt_image);
    g_texture_initialized = true;

    /* Initialize sprite buffers (dynamically allocated) */
    g_rt.max_sprites = 32;
    g_rt.num_sprites = 0;
    g_rt.sprites = (QB_SpriteBuffer *)calloc((size_t)g_rt.max_sprites, sizeof(QB_SpriteBuffer));
    if (!g_rt.sprites) {
        fprintf(stderr, "Failed to allocate sprite buffers\n");
        UnloadTexture(g_rt_texture);
        g_texture_initialized = false;
        free(g_rt.video_pages);
        free(g_rt.graphics_buffer);
        return -1;
    }

    /* Initialize text mode if needed */
    if (mode == QB_SCREEN_TEXT_MODE) {
        QB_InitTextMode();
    }

    /* Initialize viewport variables */
    QB_ViewportInit();

    QB_ClearScreen();
    return 0;
}
