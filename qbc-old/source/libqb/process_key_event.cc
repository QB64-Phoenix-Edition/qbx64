/**
 * process_key_event.cc - Process a pending KEY event and dispatch to handler
 */

#include "libqb.h"

/* Process a pending KEY event and dispatch to handler */
int QB_ProcessKeyEvent(int key_num) {
    if (key_num < 1 || key_num > g_rt.num_key_events) {
        return -1;
    }

    int idx = key_num - 1;

    if (!g_rt.key_event_pending[idx]) {
        return 0; /* No pending event */
    }

    g_rt.key_event_pending[idx] = false;
    return g_rt.key_event_handlers[idx];
}
