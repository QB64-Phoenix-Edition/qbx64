/**
 * pos.cc - QB_POS function
 */

#include "libqb.h"

/* QB_POS - Returns current cursor column (1-based) */
int QB_POS(void) {
    return g_rt.cursor_x + 1; /* QBASIC is 1-based */
}
