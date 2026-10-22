/**
 * screen_statement.cc - QB_Screen statement
 */

#include "libqb.h"

/* SCREEN statement - set video display mode */
void QB_Screen(int mode, int colorswitch, int apage, int vpage) {
    (void)colorswitch; /* Unused for now */
    (void)apage;       /* Unused for now */
    (void)vpage;       /* Unused for now */

    /* Validate mode number (0-13 for standard QBASIC modes) */
    if (mode < 0 || mode > 13) {
        /* Invalid mode - use default 640x480 */
        mode = 0;
    }

    /* For now, we only support a subset of modes with raylib */
    /* Mode 0: Text mode (80x25) */
    /* Mode 12: 640x480 16-color graphics (VGA) */
    /* Mode 13: 320x200 256-color graphics (VGA) */

    int width = 640;
    int height = 480;

    switch (mode) {
    case 0:
        /* Text mode - use default window size */
        width = 640;
        height = 480;
        break;
    case 1:
        /* 320x200 4-color graphics */
        width = 320;
        height = 200;
        break;
    case 2:
        /* 640x200 monochrome graphics */
        width = 640;
        height = 200;
        break;
    case 7:
        /* 320x200 16-color graphics (EGA) */
        width = 320;
        height = 200;
        break;
    case 8:
        /* 640x200 16-color graphics (EGA) */
        width = 640;
        height = 200;
        break;
    case 9:
        /* 640x350 16-color graphics (EGA) */
        width = 640;
        height = 350;
        break;
    case 10:
        /* 640x350 4-color graphics (EGA) */
        width = 640;
        height = 350;
        break;
    case 11:
        /* 640x480 2-color graphics */
        width = 640;
        height = 480;
        break;
    case 12:
        /* 640x480 16-color graphics (VGA) */
        width = 640;
        height = 480;
        break;
    case 13:
        /* 320x200 256-color graphics (VGA) */
        width = 320;
        height = 200;
        break;
    default:
        /* For unsupported modes, use default 640x480 */
        width = 640;
        height = 480;
        break;
    }

    /* If window is already open, close it and reopen with new dimensions */
    if (g_rt.window != NULL) {
        CloseWindow();
    }

    /* Initialize window with new dimensions */
    InitWindow(width, height, "QBASIC Runtime");
    g_rt.window = GetWindowHandle();

    /* Set screen mode in runtime state */
    g_rt.screen_mode = mode;
    g_rt.width = width;
    g_rt.height = height;

    /* Initialize graphics buffer for the new mode */
    /* Note: This is a simplified implementation - full implementation would */
    /* need to handle video pages (apage/vpage) and colorswitch parameter */
}
