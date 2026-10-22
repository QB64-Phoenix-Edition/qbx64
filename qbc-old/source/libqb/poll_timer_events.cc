/**
 * poll_timer_events.cc - Poll for TIMER events using raylib
 */

#include "libqb.h"

/* Poll for TIMER events using raylib */
void QB_PollTimerEvents(void) {
    if (!g_rt.timer_event_enabled || g_rt.timer_event_handler == 0 || g_rt.timer_interval <= 0) {
        return;
    }

    double current_time = GetTime();
    double interval_s = g_rt.timer_interval;

    /* Initialize last_trigger if not set */
    if (g_rt.timer_last_trigger == 0) {
        g_rt.timer_last_trigger = current_time;
        return;
    }

    /* Check if interval has elapsed */
    if (current_time - g_rt.timer_last_trigger >= interval_s) {
        g_rt.timer_event_pending = true;
        g_rt.timer_last_trigger = current_time;
    }
}
