/**
 * log.cc - QB_LOG function
 */

#include "libqb.h"
#include <math.h>

qb_double QB_LOG(qb_double x) {
    if (x <= 0) {
        return 0; /* QBASIC returns "Illegal function call" for non-positive log */
    }
    return log(x);
}
