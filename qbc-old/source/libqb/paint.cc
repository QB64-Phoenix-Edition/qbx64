/**
 * paint.cc - Paint (flood fill) an area
 */

#include "libqb.h"
#include <cstdlib>

/* Paint (flood fill) an area */
void QB_Paint(int x, int y, int color, int border_color) {
    if (!g_rt.graphics_buffer || x < 0 || y < 0 || x >= g_rt.width || y >= g_rt.height) {
        return;
    }

    /* Get the starting color */
    int start_color = QB_GetPixel(x, y);
    if (start_color == color) {
        return; /* Already the target color */
    }

    /* Stack-based flood fill algorithm */
    /* Dynamically allocate stack based on screen size */
    int max_stack_size = g_rt.width * g_rt.height;
    int *stack_x = (int *)malloc(max_stack_size * sizeof(int));
    int *stack_y = (int *)malloc(max_stack_size * sizeof(int));

    if (!stack_x || !stack_y) {
        if (stack_x)
            free(stack_x);
        if (stack_y)
            free(stack_y);
        return;
    }

    int stack_top = 0;
    stack_x[stack_top] = x;
    stack_y[stack_top] = y;
    stack_top++;

    while (stack_top > 0) {
        stack_top--;
        int cx = stack_x[stack_top];
        int cy = stack_y[stack_top];

        if (cx < 0 || cx >= g_rt.width || cy < 0 || cy >= g_rt.height) {
            continue;
        }

        int current_color = QB_GetPixel(cx, cy);

        /* Check if we should fill this pixel */
        if (border_color >= 0) {
            /* Stop at border color */
            if (current_color == border_color) {
                continue;
            }
        } else {
            /* Fill only pixels matching start color */
            if (current_color != start_color) {
                continue;
            }
        }

        /* Fill this pixel */
        QB_SetPixel(cx, cy, color);

        /* Push neighboring pixels onto stack */
        if (stack_top + 4 < max_stack_size) {
            if (cx + 1 < g_rt.width) {
                stack_x[stack_top] = cx + 1;
                stack_y[stack_top] = cy;
                stack_top++;
            }
            if (cx - 1 >= 0) {
                stack_x[stack_top] = cx - 1;
                stack_y[stack_top] = cy;
                stack_top++;
            }
            if (cy + 1 < g_rt.height) {
                stack_x[stack_top] = cx;
                stack_y[stack_top] = cy + 1;
                stack_top++;
            }
            if (cy - 1 >= 0) {
                stack_x[stack_top] = cx;
                stack_y[stack_top] = cy - 1;
                stack_top++;
            }
        }
    }

    free(stack_x);
    free(stack_y);
}
