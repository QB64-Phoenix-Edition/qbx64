/**
 * process_pen_event.cc - Process a pending PEN event
 */

#include "libqb.h"

/* Process a pending PEN event */
int QB_ProcessPenEvent(void) {
    if (!g_rt.pen_event_pending) {
        return 0; /* No pending event */
    }

    g_rt.pen_event_pending = false;
    return g_rt.pen_event_handler;
}
