/**
 * err.cc - QB_Err function
 */

#include "libqb.h"

/* QB_Err - Return error code
 * TODO: Error tracking infrastructure not fully implemented
 * The last_error_code field exists but is not set by error handling code
 */
int QB_Err(void) {
    return g_rt.last_error_code;
}
