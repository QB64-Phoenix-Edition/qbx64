/**
 * poll_play_events.cc - Poll for PLAY events (integrated with PLAY command)
 */

#include "libqb.h"

/* Poll for PLAY events (integrated with PLAY command) */
void QB_PollPlayEvents(void) {
    if (!g_rt.play_event_enabled || g_rt.play_event_handler == 0) {
        return;
    }

    /* Check if notes in queue is below threshold */
    if (g_rt.play_note_count > 0 && g_rt.play_notes_in_queue < g_rt.play_note_count) {
        g_rt.play_event_pending = true;
    }
}
