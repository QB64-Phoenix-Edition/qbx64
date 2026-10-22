/**
 * int_function.cc - QB_INT function
 */

#include "libqb.h"
#include <math.h>

qb_int64 QB_INT(qb_double x) {
    return (qb_int64)floor(x);
}
