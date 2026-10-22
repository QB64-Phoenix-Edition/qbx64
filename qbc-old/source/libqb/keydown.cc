/**
 * keydown.cc - KEYDOWN function
 */

#include "libqb.h"

/* KEYDOWN function */
int QB_KeyDown(int keycode) {
    /* Map QBASIC keycode to raylib Key enum */
    if (keycode >= 0 && keycode <= 255) {
        return IsKeyDown(keycode) ? 1 : 0;
    }
    return 0;
}
