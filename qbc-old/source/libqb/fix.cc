/**
 * fix.cc - QB_FIX function
 */

#include "libqb.h"
#include <math.h>

qb_int64 QB_FIX(qb_double x) {
    return (qb_int64)(x >= 0 ? floor(x) : ceil(x));
}
