/**
 * event_control.cc - Event control functions
 */

#include "libqb.h"

/* Event control functions */
void QB_SetKeyEventHandler(int key_num, int line_number) {
    if (key_num >= 1 && key_num <= g_rt.num_key_events) {
        g_rt.key_event_handlers[key_num - 1] = line_number;
    }
}

void QB_KeyEventOn(int key_num) {
    if (key_num >= 1 && key_num <= g_rt.num_key_events) {
        g_rt.key_event_enabled[key_num - 1] = true;
    }
}

void QB_KeyEventOff(int key_num) {
    if (key_num >= 1 && key_num <= g_rt.num_key_events) {
        g_rt.key_event_enabled[key_num - 1] = false;
    }
}

void QB_KeyEventStop(int key_num) {
    if (key_num >= 1 && key_num <= g_rt.num_key_events) {
        g_rt.key_event_enabled[key_num - 1] = false;
        g_rt.key_event_pending[key_num - 1] = false;
    }
}

void QB_SetTimerEventHandler(double interval, int line_number) {
    g_rt.timer_interval = interval;
    g_rt.timer_event_handler = line_number;
}

void QB_TimerEventOn(void) {
    g_rt.timer_event_enabled = true;
}

void QB_TimerEventOff(void) {
    g_rt.timer_event_enabled = false;
}

void QB_TimerEventStop(void) {
    g_rt.timer_event_enabled = false;
    g_rt.timer_event_pending = false;
}

void QB_SetPenEventHandler(int line_number) {
    g_rt.pen_event_handler = line_number;
}

void QB_PenEventOn(void) {
    g_rt.pen_event_enabled = true;
}

void QB_PenEventOff(void) {
    g_rt.pen_event_enabled = false;
}

void QB_PenEventStop(void) {
    g_rt.pen_event_enabled = false;
    g_rt.pen_event_pending = false;
}

void QB_SetStrigEventHandler(int strig_num, int line_number) {
    if (strig_num >= 0 && strig_num < g_rt.num_strig_events) {
        g_rt.strig_event_handler = line_number;
    }
}

void QB_StrigEventOn(int strig_num) {
    if (strig_num >= 0 && strig_num < g_rt.num_strig_events) {
        g_rt.strig_event_enabled = true;
    }
}

void QB_StrigEventOff(int strig_num) {
    if (strig_num >= 0 && strig_num < g_rt.num_strig_events) {
        g_rt.strig_event_enabled = false;
    }
}

void QB_StrigEventStop(int strig_num) {
    if (strig_num >= 0 && strig_num < g_rt.num_strig_events) {
        g_rt.strig_event_enabled = false;
        g_rt.strig_event_pending[strig_num] = false;
    }
}

void QB_SetPlayEventHandler(int note_count, int line_number) {
    g_rt.play_note_count = note_count;
    g_rt.play_event_handler = line_number;
}

void QB_PlayEventOn(void) {
    g_rt.play_event_enabled = true;
}

void QB_PlayEventOff(void) {
    g_rt.play_event_enabled = false;
}

void QB_PlayEventStop(void) {
    g_rt.play_event_enabled = false;
    g_rt.play_event_pending = false;
}
