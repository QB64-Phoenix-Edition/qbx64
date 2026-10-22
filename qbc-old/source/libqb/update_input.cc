/**
 * update_input.cc - Update input state
 */

#include "libqb.h"

/* Update input state */
void QB_UpdateInput(void) {
    /* Check for window close request */
    if (WindowShouldClose()) {
        /* Will be handled in main loop */
    }
}
