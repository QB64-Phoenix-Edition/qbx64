/**
 * clng.cc - QB_CLNG function
 */

#include "libqb.h"
#include <math.h>

qb_int32 QB_CLNG(qb_double x) {
    /* Banker's rounding: round half to even */
    /* Use rint() which implements banker's rounding (round half to even) */
    double rounded = rint(x);

    /* Range check for int32_t (modern limits, no strict legacy limits) */
    if (rounded < INT32_MIN || rounded > INT32_MAX) {
        QB_Error(QB_ERR_OVERFLOW);
        return 0;
    }

    return (qb_int32)rounded;
}
