/**
 * sleep.cc - QB_Sleep statement
 */

#include "libqb.h"

/* QB_Sleep - Sleep for specified duration (in seconds) */
void QB_Sleep(double duration) {
    WaitTime(duration);
}
