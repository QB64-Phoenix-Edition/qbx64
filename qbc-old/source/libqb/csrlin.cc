/**
 * csrlin.cc - QB_CSRLIN function
 */

#include "libqb.h"

/* QB_CSRLIN - Returns current cursor row (1-based) */
int QB_CSRLIN(void) {
    return g_rt.cursor_y + 1; /* QBASIC is 1-based */
}
