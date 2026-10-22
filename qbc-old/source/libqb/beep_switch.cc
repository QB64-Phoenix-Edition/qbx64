/**
 * beep_switch.cc - BEEP switch statement (Tandy/PCjr)
 */

#include "libqb.h"
#include <cstring>

/* External sound globals */
extern bool audio_device_open;

/* BEEP switch state - internal speaker */
bool beep_on = true;

/* BEEP switch - toggle internal speaker ON/OFF */
void QB_BeepSwitch(const std::string &state) {
    if (state == "ON") {
        beep_on = true;
    } else if (state == "OFF") {
        beep_on = false;
    }
    /* Invalid state strings are silently ignored (QBASIC behavior) */
}
