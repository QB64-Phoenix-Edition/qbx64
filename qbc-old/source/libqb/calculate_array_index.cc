/**
 * calculate_array_index.cc - Helper function to calculate array index from multi-dimensional indices
 */

#include "libqb.h"

/* Helper function to calculate array index from multi-dimensional indices */
int calculate_array_index(QB_Variable *var, const int *indices) {
    int index = 0;
    int multiplier = 1;

    for (int i = var->dimensions - 1; i >= 0; i--) {
        if (indices[i] < 0 || indices[i] >= var->dim_sizes[i]) {
            return -1; /* Out of range */
        }
        index += indices[i] * multiplier;
        multiplier *= var->dim_sizes[i];
    }

    return index;
}
