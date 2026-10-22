/**
 * process_strig_event.cc - Process a pending STRIG event
 */

#include "libqb.h"

/* Process a pending STRIG event */
int QB_ProcessStrigEvent(int strig_num) {
    if (strig_num < 0 || strig_num >= g_rt.num_strig_events) {
        return -1;
    }

    if (!g_rt.strig_event_pending[strig_num]) {
        return 0; /* No pending event */
    }

    g_rt.strig_event_pending[strig_num] = false;
    return g_rt.strig_event_handler;
}
