/**
 * initialize.cc - Runtime initialization
 */

#include "libqb.h"
#include <cstdlib>
#include <cstring>

/* Runtime initialization */
int QB_Initialize() {
    if (g_rt.initialized) {
        return 0; /* Already initialized */
    }

    /* Initialize raylib window and audio (skip if DISPLAY not set for headless
     * environments) */
    if (getenv("DISPLAY") != NULL) {
        InitWindow(640, 480, "QBASIC Runtime");
        g_rt.window = GetWindowHandle();
    } else {
        g_rt.window = NULL;
        fprintf(stderr, "Warning: DISPLAY not set, running in headless mode (no graphics)\n");
    }

    /* Initialize graphics in text mode by default (skip if headless) */
    if (g_rt.window != NULL) {
        if (QB_InitGraphics(QB_SCREEN_TEXT_MODE) != 0) {
            CloseWindow();
            return -1;
        }
    }

    /* Initialize sound (optional - may fail in headless environments) */
    if (QB_InitSound() != 0) {
        fprintf(stderr, "Warning: Sound initialization failed\n");
        g_rt.sound_enabled = false;
    } else {
        g_rt.sound_enabled = true;
    }

    /* Initialize last graphics position */
    g_rt.last_x = 0;
    g_rt.last_y = 0;

    /* Initialize floating-point graphics variables */
    g_rt.aspect_ratio = 1.0;
    g_rt.phys_to_log_xdif = 0.0;
    g_rt.phys_to_log_ydif = 0.0;
    g_rt.window_xdisp = 0.0;
    g_rt.window_ydisp = 0.0;
    g_rt.graphics_cursor_fx = 0.0;
    g_rt.graphics_cursor_fy = 0.0;

    /* Initialize key buffer (dynamically allocated) */
    g_rt.key_buffer_capacity = 256;
    g_rt.key_buffer = (char *)malloc(g_rt.key_buffer_capacity);
    if (!g_rt.key_buffer) {
        fprintf(stderr, "Failed to allocate key buffer\n");
        QB_Shutdown();
        return -1;
    }
    g_rt.key_buffer_len = 0;
    memset(g_rt.key_buffer, 0, g_rt.key_buffer_capacity);

    /* Initialize command line */
    g_rt.command_line = NULL;

    /* Initialize event handling (dynamically allocated) */
    QB_InitEvents();

    /* Initialize file descriptor array */
    memset(g_rt.file_descriptors, 0, sizeof(g_rt.file_descriptors));

    g_rt.initialized = true;
    return 0;
}
