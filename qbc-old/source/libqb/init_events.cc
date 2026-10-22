/**
 * init_events.cc - Initialize event handling state
 */

#include "libqb.h"
#include <stdlib.h>

/* Initialize event handling state */
void QB_InitEvents(void) {
    /* Initialize KEY events (dynamically allocate for 30 keys) */
    g_rt.num_key_events = 30;
    g_rt.key_event_enabled = (bool *)calloc(g_rt.num_key_events, sizeof(bool));
    g_rt.key_event_handlers = (int *)calloc(g_rt.num_key_events, sizeof(int));
    g_rt.key_event_pending = (bool *)calloc(g_rt.num_key_events, sizeof(bool));
    g_rt.key_last_press_time = (double *)calloc(g_rt.num_key_events, sizeof(double));

    /* Initialize TIMER event */
    g_rt.timer_event_enabled = false;
    g_rt.timer_event_handler = 0;
    g_rt.timer_event_pending = false;
    g_rt.timer_interval = 0;
    g_rt.timer_last_trigger = 0;

    /* Initialize PEN event */
    g_rt.pen_event_enabled = false;
    g_rt.pen_event_handler = 0;
    g_rt.pen_event_pending = false;
    g_rt.pen_down = false;
    g_rt.pen_last_x = 0;
    g_rt.pen_last_y = 0;

    /* Initialize STRIG events (dynamically allocate for 4 triggers) */
    g_rt.num_strig_events = 4;
    g_rt.strig_event_enabled = false;
    g_rt.strig_event_handler = 0;
    g_rt.strig_event_pending = (bool *)calloc(g_rt.num_strig_events, sizeof(bool));
    g_rt.strig_state = (bool *)calloc(g_rt.num_strig_events, sizeof(bool));
    g_rt.strig_last_press_time = (double *)calloc(g_rt.num_strig_events, sizeof(double));

    /* Initialize PLAY event */
    g_rt.play_event_enabled = false;
    g_rt.play_event_handler = 0;
    g_rt.play_event_pending = false;
    g_rt.play_note_count = 0;
    g_rt.play_notes_in_queue = 0;
}
