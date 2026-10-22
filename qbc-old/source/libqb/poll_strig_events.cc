/**
 * poll_strig_events.cc - Poll for STRIG events using raylib (keyboard/mouse emulation)
 */

#include "libqb.h"

/* Poll for STRIG events using raylib (keyboard/mouse emulation) */
void QB_PollStrigEvents(void) {
    if (!g_rt.strig_event_enabled || g_rt.strig_event_handler == 0) {
        return;
    }

    double current_time = GetTime();

    /* STRIG(0): Left Ctrl (joystick button 0) */
    bool strig0 = IsKeyDown(KEY_LEFT_CONTROL);
    if (strig0 && !g_rt.strig_state[0]) {
        /* Trigger pressed */
        if (current_time - g_rt.strig_last_press_time[0] > 0.1) {
            g_rt.strig_event_pending[0] = true;
            g_rt.strig_last_press_time[0] = current_time;
        }
    }
    g_rt.strig_state[0] = strig0;

    /* STRIG(1): Left Alt (joystick button 1) */
    bool strig1 = IsKeyDown(KEY_LEFT_ALT);
    if (strig1 && !g_rt.strig_state[1]) {
        if (current_time - g_rt.strig_last_press_time[1] > 0.1) {
            g_rt.strig_event_pending[1] = true;
            g_rt.strig_last_press_time[1] = current_time;
        }
    }
    g_rt.strig_state[1] = strig1;

    /* STRIG(2): Right Ctrl (joystick button 2) */
    bool strig2 = IsKeyDown(KEY_RIGHT_CONTROL);
    if (strig2 && !g_rt.strig_state[2]) {
        if (current_time - g_rt.strig_last_press_time[2] > 0.1) {
            g_rt.strig_event_pending[2] = true;
            g_rt.strig_last_press_time[2] = current_time;
        }
    }
    g_rt.strig_state[2] = strig2;

    /* STRIG(3): Right Alt (joystick button 3) */
    bool strig3 = IsKeyDown(KEY_RIGHT_ALT);
    if (strig3 && !g_rt.strig_state[3]) {
        if (current_time - g_rt.strig_last_press_time[3] > 0.1) {
            g_rt.strig_event_pending[3] = true;
            g_rt.strig_last_press_time[3] = current_time;
        }
    }
    g_rt.strig_state[3] = strig3;
}
