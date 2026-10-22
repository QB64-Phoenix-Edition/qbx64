/**
 * command_line.cc - Command line functions
 */

#include "libqb.h"
#include <stdlib.h>
#include <string.h>

/* Command line functions */
const char *QB_GetCommandLine(void) {
    return g_rt.command_line ? g_rt.command_line : "";
}

void QB_SetCommandLine(const char *cmdline) {
    if (g_rt.command_line != NULL) {
        free(g_rt.command_line);
    }
    if (cmdline != NULL) {
        g_rt.command_line = strdup(cmdline);
    } else {
        g_rt.command_line = NULL;
    }
}
