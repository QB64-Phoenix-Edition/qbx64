/**
 * get_window.cc - QB_GetWindow function
 */

#include "libqb.h"

/* Get raylib window reference (for event handling) */
void *QB_GetWindow(void) {
    return NULL; /* raylib manages window globally via IsWindowShouldClose() */
}
