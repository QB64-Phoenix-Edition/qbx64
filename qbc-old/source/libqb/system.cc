/**
 * system.cc - QB_System statement
 */

#include "libqb.h"
#include <stdlib.h>

/* QB_System - Exit program with specified exit code
 * code: Exit code to return to the operating system
 */
void QB_System(int code) {
    QB_Shutdown();
    exit(code);
}
