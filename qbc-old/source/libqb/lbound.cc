/**
 * lbound.cc - QB_LBOUND function
 */

#include "libqb.h"

/* QB_LBOUND - Get lower bound of array dimension
 * array_name: Name of the array
 * dimension: Dimension to query (1-based)
 * Returns the lower bound of the specified dimension
 */
int QB_LBOUND(const std::string &array_name, int dimension) {
    /* QBASIC default lower bound is 0 unless OPTION BASE is specified */
    /* For now, return 0 as the default */
    (void)array_name;
    (void)dimension;
    return 0;
}
