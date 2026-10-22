/**
 * locate.cc - LOCATE statement
 */

#include "libqb.h"

/* LOCATE statement */
void QB_Locate(int row, int col, int c_vis, int c_start, int c_stop) {
    /* Convert 1-based row/col to 0-based for QB_TextSetCursor */
    int x = (col == -1) ? g_rt.cursor_x : col - 1;
    int y = (row == -1) ? g_rt.cursor_y : row - 1;

    /* Set cursor position */
    QB_TextSetCursor(x, y);

    /* Ignore cursor visibility and size for now (not implemented) */
    (void)c_vis;
    (void)c_start;
    (void)c_stop;
}
