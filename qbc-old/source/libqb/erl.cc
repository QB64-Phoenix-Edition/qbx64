/**
 * erl.cc - QB_Erl function
 */

#include "libqb.h"

/* QB_Erl - Return error line number
 * TODO: Error tracking infrastructure not fully implemented
 * The last_error_line field exists but is not set by error handling code
 */
qb_int64 QB_Erl(void) {
    return g_rt.last_error_line;
}
