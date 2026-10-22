/**
 * sqr.cc - QB_SQR function
 */

#include "libqb.h"
#include <math.h>

qb_double QB_SQR(qb_double x) {
    if (x < 0) {
        return 0; /* QBASIC returns "Illegal function call" for negative sqrt */
    }
    return sqrt(x);
}
