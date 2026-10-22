/**
 * abs.cc - QB_ABS function
 */

#include "libqb.h"
#include <cmath>

qb_double QB_ABS(qb_double x) {
    return std::fabs(x);
}
