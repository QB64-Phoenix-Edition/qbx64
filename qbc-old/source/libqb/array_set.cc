/**
 * array_set.cc - Array operations - set element functions
 */

#include "libqb.h"

/* External helper functions */
extern QB_Variable *find_variable(const std::string &name);
extern int calculate_array_index(QB_Variable *var, const int *indices);

/* Array operations - set integer element */
int QB_SetArrayElementInt(const std::string &name, const int *indices, qb_int64 value) {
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

    var->array_data[index].as_int64 = value;
    return QB_OK;
}

/* Array operations - set double element */
int QB_SetArrayElementDouble(const std::string &name, const int *indices, qb_double value) {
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

    var->array_data[index].as_double = value;
    return QB_OK;
}

/* Array operations - set string element */
int QB_SetArrayElementString(const std::string &name, const int *indices, const std::string &value) {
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

    /* std::string handles its own memory */
    var->array_data[index].as_string = value;

    return QB_OK;
}
