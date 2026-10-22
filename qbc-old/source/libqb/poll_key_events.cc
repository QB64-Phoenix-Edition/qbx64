/**
 * poll_key_events.cc - Poll for KEY events using raylib
 */

#include "libqb.h"

/* Poll for KEY events using raylib */
void QB_PollKeyEvents(void) {
    double current_time = GetTime();

    /* Check F1-F10 */
    for (int i = 0; i < 10; i++) {
        int raylib_key = KEY_F1 + i;
        if (IsKeyDown(raylib_key)) {
            int key_num = i + 1; /* KEY(1) = F1, KEY(10) = F10 */
            int idx = key_num - 1;

            if (g_rt.key_event_enabled[idx] && g_rt.key_event_handlers[idx] > 0) {
                if (current_time - g_rt.key_last_press_time[idx] > 0.1) {
                    g_rt.key_event_pending[idx] = true;
                    g_rt.key_last_press_time[idx] = current_time;
                }
            }
        }
    }

    /* Check Alt combinations for KEY(11)-KEY(30) */
    if (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)) {
        /* Alt+Q,W,E,R,T,Y,U,I,O,P for KEY(11)-KEY(20) */
        int alt_keys1[] = {KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P};
        for (int i = 0; i < 10; i++) {
            if (IsKeyDown(alt_keys1[i])) {
                int key_num = 11 + i;
                int idx = key_num - 1;

                if (g_rt.key_event_enabled[idx] && g_rt.key_event_handlers[idx] > 0) {
                    if (current_time - g_rt.key_last_press_time[idx] > 0.1) {
                        g_rt.key_event_pending[idx] = true;
                        g_rt.key_last_press_time[idx] = current_time;
                    }
                }
            }
        }

        /* Alt+A,S,D,F,G,H,J,K,L,; for KEY(21)-KEY(30) */
        int alt_keys2[] = {KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON};
        for (int i = 0; i < 10; i++) {
            if (IsKeyDown(alt_keys2[i])) {
                int key_num = 21 + i;
                int idx = key_num - 1;

                if (g_rt.key_event_enabled[idx] && g_rt.key_event_handlers[idx] > 0) {
                    if (current_time - g_rt.key_last_press_time[idx] > 0.1) {
                        g_rt.key_event_pending[idx] = true;
                        g_rt.key_last_press_time[idx] = current_time;
                    }
                }
            }
        }
    }
}
