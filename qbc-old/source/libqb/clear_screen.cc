/**
 * clear_screen.cc - Clear the screen
 */

#include "libqb.h"
#include <cstring>

/* Clear the screen */
void QB_ClearScreen() {
    if (!g_rt.graphics_buffer) {
        return;
    }

    memset(g_rt.graphics_buffer, 0, g_rt.width * g_rt.height * sizeof(unsigned int));

    if (g_rt.screen_mode == QB_SCREEN_TEXT_MODE) {
        QB_TextClear();
    }
}
