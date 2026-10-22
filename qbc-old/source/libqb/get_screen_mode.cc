/**
 * get_screen_mode.cc - Get current screen mode
 */

#include "libqb.h"

/* Get current screen mode */
int QB_GetScreenMode(void) {
    return g_rt.screen_mode;
}
