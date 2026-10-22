/**
 * array_get.cc - Array operations - get element functions
 */

#include "libqb.h"

/* External helper functions */
extern QB_Variable *find_variable(const std::string &name);
extern int calculate_array_index(QB_Variable *var, const int *indices);

/* Array operations - get integer element */
int QB_GetArrayElementInt(const std::string &name, const int *indices, qb_int64 *value) {
    if (!indices || !value) {
        return QB_ERR_ILLEGAL_FC;
    }

    QB_Variable *var = find_variable(name);
    if (!var || !var->is_array) {
        return QB_ERR_VAR_REQUIRED;
    }

    int index = calculate_array_index(var, indices);
    if (index < 0) {
        return QB_ERR_SUBSCRIPT_RANGE;
    }

    *value = var->array_data[index].as_int64;
    return QB_OK;
}

/* Array operations - get double element */
int QB_GetArrayElementDouble(const std::string &name, const int *indices, qb_double *value) {
    if (!indices || !value) {
        return QB_ERR_ILLEGAL_FC;
    }

    QB_Variable *var = find_variable(name);
    if (!var || !var->is_array) {
        return QB_ERR_VAR_REQUIRED;
    }

    int index = calculate_array_index(var, indices);
    if (index < 0) {
        return QB_ERR_SUBSCRIPT_RANGE;
    }

    *value = var->array_data[index].as_double;
    return QB_OK;
}

/* Array operations - get string element */
int QB_GetArrayElementString(const std::string &name, const int *indices, std::string &value) {
    if (!indices) {
        return QB_ERR_ILLEGAL_FC;
    }

    QB_Variable *var = find_variable(name);
    if (!var || !var->is_array) {
        return QB_ERR_VAR_REQUIRED;
    }

    int index = calculate_array_index(var, indices);
    if (index < 0) {
        return QB_ERR_SUBSCRIPT_RANGE;
    }

    value = var->array_data[index].as_string;
    return QB_OK;
}
