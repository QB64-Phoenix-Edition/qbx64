/**
 * sound_switch.cc - SOUND switch statement (Tandy/PCjr)
 */

#include "libqb.h"

/* External sound globals */
extern bool audio_device_open;

/* SOUND switch state - external speaker */
bool sound_on = true;

/* SOUND switch - toggle external speaker ON/OFF */
void QB_SoundSwitch(const std::string &state) {
    if (state == "ON") {
        sound_on = true;
    } else if (state == "OFF") {
        sound_on = false;
    }
    /* Invalid state strings are silently ignored (QBASIC behavior) */
}
