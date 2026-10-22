/**
 * shutdown.cc - Runtime shutdown
 */

#include "libqb.h"
#include <cstdlib>

/* Runtime shutdown */
void QB_Shutdown() {
    if (!g_rt.initialized) {
        return;
    }

    /* Free command line */
    if (g_rt.command_line != NULL) {
        free(g_rt.command_line);
        g_rt.command_line = NULL;
    }

    /* Free key buffer */
    if (g_rt.key_buffer != NULL) {
        free(g_rt.key_buffer);
        g_rt.key_buffer = NULL;
    }

    /* Free event handling arrays */
    if (g_rt.key_event_enabled)
        free(g_rt.key_event_enabled);
    if (g_rt.key_event_handlers)
        free(g_rt.key_event_handlers);
    if (g_rt.key_event_pending)
        free(g_rt.key_event_pending);
    if (g_rt.key_last_press_time)
        free(g_rt.key_last_press_time);
    if (g_rt.strig_event_pending)
        free(g_rt.strig_event_pending);
    if (g_rt.strig_state)
        free(g_rt.strig_state);
    if (g_rt.strig_last_press_time)
        free(g_rt.strig_last_press_time);

    /* Free all variables */
    QB_ClearAllVariables();

    /* Close all open files */
    for (int i = 1; i < 256; i++) {
        if (g_rt.file_descriptors[i] != NULL) {
            fclose(g_rt.file_descriptors[i]);
            g_rt.file_descriptors[i] = NULL;
        }
    }

    QB_ShutdownSound();
    if (g_rt.window != NULL) {
        QB_ShutdownGraphics();
        CloseWindow();
    }

    g_rt.initialized = false;
}
