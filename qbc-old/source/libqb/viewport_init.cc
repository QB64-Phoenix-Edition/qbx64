/**
 * viewport_init.cc - Graphics initialization functions
 */

#include "libqb.h"

/* Graphics initialization functions */
void QB_GraphicsInit() { /* Called at runtime initialization */ }

void QB_ViewportInit() {
    g_rt.line_style = 0xFFFF;
    QB_ViewportExtInit();
    QB_GraphicsCursorInit();
}

void QB_ViewportExtInit() {
    g_rt.view_screen_flag = 0;
    g_rt.view_screen_count = 0;
    g_rt.viewport_width = g_rt.width;
    g_rt.viewport_height = g_rt.height;
    g_rt.viewport_xmin = 0;
    g_rt.viewport_ymin = 0;
    g_rt.viewport_xoff = 0;
    g_rt.viewport_yoff = 0;
    g_rt.viewport_xmax = g_rt.viewport_width;
    g_rt.viewport_ymax = g_rt.viewport_height;
}

void QB_GraphicsCursorInit() {
    int cx;
    int cy;
    int vx1;
    int vx2;
    int vy1;
    int vy2;

    if (g_rt.view_screen_count == 0) {
        vx1 = 0;
        vx2 = g_rt.viewport_width;
        vy1 = 0;
        vy2 = g_rt.viewport_height;
    } else {
        vx1 = g_rt.viewport_xmin;
        vx2 = g_rt.viewport_xmax;
        vy1 = g_rt.viewport_ymin;
        vy2 = g_rt.viewport_ymax;
    }

    g_rt.viewport_xdif = vx2 - vx1;
    cx = vx1 + (g_rt.viewport_xdif + 1) / 2;
    g_rt.graphics_cursor_x = cx;

    g_rt.viewport_ydif = vy2 - vy1;
    cy = vy1 + (g_rt.viewport_ydif + 1) / 2;
    g_rt.graphics_cursor_y = cy;
}

void QB_ViewportMapCenter() {
    g_rt.draw_scale = 0;
    g_rt.draw_angle = 0;
    g_rt.draw_fracx = 32768;
}

void QB_GraphicsReset() {
    QB_ViewportInit();
}

void QB_GraphicsStateReset() {
    g_rt.line_style = 0xFFFF;
    g_rt.draw_scale = 0;
    g_rt.draw_angle = 0;
}

void QB_FPGraphicsInit() {
    g_rt.aspect_ratio = 1.0;
    g_rt.phys_to_log_xdif = 0.0;
    g_rt.phys_to_log_ydif = 0.0;
    g_rt.window_xdisp = 0.0;
    g_rt.window_ydisp = 0.0;
    g_rt.graphics_cursor_fx = 0.0;
    g_rt.graphics_cursor_fy = 0.0;
}
