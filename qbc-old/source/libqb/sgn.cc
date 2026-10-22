/**
 * sgn.cc - QB_SGN function
 */

#include "libqb.h"

qb_int64 QB_SGN(qb_double x) {
    if (x > 0)
        return 1;
    if (x < 0)
        return -1;
    return 0;
}
