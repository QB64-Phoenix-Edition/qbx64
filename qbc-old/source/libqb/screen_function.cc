/**
 * screen_function.cc - QB_SCREEN function (reads character/attribute from screen)
 */

#include "libqb.h"

/* QB_SCREEN - Returns character or attribute at screen position
 * row: Row number (1-based)
 * col: Column number (1-based)
 * mode: 0 = return character, 1 = return attribute
 * Returns: Character code or attribute byte at specified position
 */
qb_int64 QB_SCREEN(qb_int64 row, qb_int64 col, qb_int64 mode) {
    /* Convert from 1-based QBASIC to 0-based internal */
    int r = (int)row - 1;
    int c = (int)col - 1;

    /* Bounds checking */
    if (r < 0 || r >= g_rt.text_height || c < 0 || c >= g_rt.text_width) {
        return 0; /* Out of bounds */
    }

    if (mode == 0) {
        /* Return character */
        return (qb_int64)(unsigned char)g_rt.text_buffer_pages[g_rt.active_text_page][r][c];
    } else {
        /* Return attribute */
        return (qb_int64)(unsigned char)g_rt.text_attr_pages[g_rt.active_text_page][r][c];
    }
}
