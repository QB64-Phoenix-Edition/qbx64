/**
 * play_switch.cc - PLAY switch statement (Tandy/PCjr)
 */

#include "libqb.h"

/* PLAY switch state - event trapping */
static bool play_on = true;
static bool play_stop = false;

/* PLAY switch - toggle event trapping ON/OFF/STOP */
void QB_PlaySwitch(const std::string &state) {
    if (state == "ON") {
        play_on = true;
        play_stop = false;
    } else if (state == "OFF") {
        play_on = false;
        play_stop = false;
    } else if (state == "STOP") {
        play_on = false;
        play_stop = true;
    }
    /* Invalid state strings are silently ignored (QBASIC behavior) */
}
