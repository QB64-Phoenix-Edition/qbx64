/**
 * play_function.cc - PLAY function (Tandy/PCjr)
 */

#include "libqb.h"

/* PLAY function - returns number of notes still in music buffer */
int QB_PlayFunction(void) {
    /* Our PLAY implementation is synchronous (foreground mode only)
     * In foreground mode, PLAY(n) always returns 0 because there is no
     * background music queue. A full implementation would track notes in
     * a background buffer (max 32) and return the count.
     */
    return 0;
}
