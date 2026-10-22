/**
 * process_play_event.cc - Process a pending PLAY event
 */

#include "libqb.h"

/* Process a pending PLAY event */
int QB_ProcessPlayEvent(void) {
    if (!g_rt.play_event_pending) {
        return 0; /* No pending event */
    }

    g_rt.play_event_pending = false;
    return g_rt.play_event_handler;
}
