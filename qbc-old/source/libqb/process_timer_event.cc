/**
 * process_timer_event.cc - Process a pending TIMER event
 */

#include "libqb.h"

/* Process a pending TIMER event */
int QB_ProcessTimerEvent(void) {
    if (!g_rt.timer_event_pending) {
        return 0; /* No pending event */
    }

    g_rt.timer_event_pending = false;
    return g_rt.timer_event_handler;
}
