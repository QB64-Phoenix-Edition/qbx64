/**
 * process_events.cc - Process events
 */

#include "libqb.h"

/* Process events */
void QB_ProcessEvents(void) {
    QB_PollKeyEvents();
    QB_PollTimerEvents();
    QB_PollPenEvents();
    QB_PollStrigEvents();
    QB_PollPlayEvents();
}
