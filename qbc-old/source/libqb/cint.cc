/**
 * cint.cc - QB_CINT function
 */

#include "libqb.h"
#include <math.h>

qb_int16 QB_CINT(qb_double x) {
    /* Banker's rounding: round half to even */
    /* Use rint() which implements banker's rounding (round half to even) */
    double rounded = rint(x);

    /* Range check for int16_t (modern limits, no strict legacy limits) */
    if (rounded < INT16_MIN || rounded > INT16_MAX) {
        QB_Error(QB_ERR_OVERFLOW);
        return 0;
    }

    return (qb_int16)rounded;
}
