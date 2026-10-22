/**
 * clear.cc - QB_Clear statement
 */

#include "libqb.h"

/* QB_Clear - Clear all variables and reset state
 * Clears all variables, closes all open files, resets stack
 */
void QB_Clear(void) {
    /* Close all open files */
    for (int i = 1; i <= 255; i++) {
        if (g_rt.file_descriptors[i] != NULL) {
            QB_Close(i);
        }
    }

    /* Clear all variables */
    QB_ClearAllVariables();

    /* Reset GOSUB stack */
    QB_GosubClear();

    /* Reset error handling (if implemented) */
    g_rt.last_error_code = QB_OK;
}
