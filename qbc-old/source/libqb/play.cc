/**
 * play.cc - Play a music string
 */

#include "libqb.h"

/* Play a music string */
void QB_Play(const char *notes) {
    if (!notes || !g_rt.sound_enabled) {
        return;
    }

    /* Check speaker switches - PLAY uses external speaker */
    if (!sound_on) {
        return;
    }

    QB_ParsePlayString(notes);
}
