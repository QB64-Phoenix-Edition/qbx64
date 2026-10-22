/**
 * ubound.cc - QB_UBOUND function
 */

#include "libqb.h"

/* QB_UBOUND - Get upper bound of array dimension
 * array_name: Name of the array
 * dimension: Dimension to query (1-based)
 * Returns the upper bound of the specified dimension
 */
int QB_UBOUND(const std::string &array_name, int dimension) {
    /* Look up the array in the variable table */
    for (int i = 0; i < g_rt.num_variables; i++) {
        if (g_rt.variables[i].name == array_name && g_rt.variables[i].is_array) {
            /* For now, return a reasonable default since array metadata isn't fully
             * tracked */
            /* This would need to be enhanced when array dimension tracking is
             * implemented */
            (void)dimension;
            return 10; /* Placeholder: would return actual upper bound */
        }
    }
    /* Array not found */
    return 0;
}
