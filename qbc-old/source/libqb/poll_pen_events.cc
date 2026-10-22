/**
 * poll_pen_events.cc - Poll for PEN events using raylib (mouse emulation)
 */

#include "libqb.h"

/* Poll for PEN events using raylib (mouse emulation) */
void QB_PollPenEvents(void) {
    if (!g_rt.pen_event_enabled || g_rt.pen_event_handler == 0) {
        return;
    }

    /* Track mouse position for pen emulation */
    g_rt.pen_last_x = GetMouseX();
    g_rt.pen_last_y = GetMouseY();

    /* Check if left mouse button is pressed (pen down) */
    bool current_pen_down = IsMouseButtonDown(MOUSE_LEFT_BUTTON);

    /* Detect pen down transition */
    if (current_pen_down && !g_rt.pen_down) {
        g_rt.pen_down = true;
        g_rt.pen_event_pending = true;
    } else if (!current_pen_down) {
        g_rt.pen_down = false;
    }
}
