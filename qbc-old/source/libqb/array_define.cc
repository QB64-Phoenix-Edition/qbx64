/**
 * array_define.cc - Array operations - define array
 */

#include "libqb.h"
#include <stdlib.h>
#include <string.h>

/* External helper functions */
extern QB_Variable *find_variable(const std::string &name);
extern QB_Variable *create_variable(const std::string &name, int type);
extern void free_variable(QB_Variable *var);

/* Array operations - define array */
int QB_DefineArray(const std::string &name, int type, int dimensions, const int *dim_sizes) {
    if (name.empty() || dimensions <= 0 || !dim_sizes) {
        return QB_ERR_ILLEGAL_FC;
    }

    /* Check if array already exists */
    QB_Variable *var = find_variable(name);
    if (var) {
        return QB_ERR_DUP_DEF;
    }

    /* Create new variable */
    var = create_variable(name, type);
    if (!var) {
        return QB_ERR_OUT_OF_MEMORY;
    }

    var->is_array = true;
    var->dimensions = dimensions;

    /* Copy dimension sizes */
    var->dim_sizes = (int *)malloc(dimensions * sizeof(int));
    if (!var->dim_sizes) {
        free_variable(var);
        return QB_ERR_OUT_OF_MEMORY;
    }
    memcpy(var->dim_sizes, dim_sizes, dimensions * sizeof(int));

    /* Calculate total number of elements */
    int total_elements = 1;
    for (int i = 0; i < dimensions; i++) {
        if (dim_sizes[i] <= 0) {
            free_variable(var);
            return QB_ERR_ILLEGAL_FC;
        }
        total_elements *= dim_sizes[i];
    }

    /* Allocate array data */
    var->array_data = (QB_Value *)calloc(total_elements, sizeof(QB_Value));
    if (!var->array_data) {
        free_variable(var);
        return QB_ERR_OUT_OF_MEMORY;
    }

    return QB_OK;
}
