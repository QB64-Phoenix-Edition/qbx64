/**
 * variable_get.cc - Variable storage - get functions
 */

#include "libqb.h"

/* External helper function */
extern QB_Variable *find_variable(const std::string &name);

/* Variable storage - get integer variable */
int QB_GetVariableInt(const std::string &name, qb_int64 *value) {
    if (!value) {
        return QB_ERR_ILLEGAL_FC;
    }

    QB_Variable *var = find_variable(name);
    if (!var) {
        return QB_ERR_VAR_REQUIRED;
    }

    if (var->type != QB_TYPE_I8 && var->type != QB_TYPE_I4 && var->type != QB_TYPE_I2) {
        return QB_ERR_TYPE_MISMATCH;
    }

    *value = var->value.as_int64;
    return QB_OK;
}

/* Variable storage - get double variable */
int QB_GetVariableDouble(const std::string &name, qb_double *value) {
    if (!value) {
        return QB_ERR_ILLEGAL_FC;
    }

    QB_Variable *var = find_variable(name);
    if (!var) {
        return QB_ERR_VAR_REQUIRED;
    }

    if (var->type == QB_TYPE_I8 || var->type == QB_TYPE_I4 || var->type == QB_TYPE_I2) {
        *value = (qb_double)var->value.as_int64;
    } else if (var->type == QB_TYPE_R8 || var->type == QB_TYPE_R4) {
        *value = var->value.as_double;
    } else {
        return QB_ERR_TYPE_MISMATCH;
    }

    return QB_OK;
}

/* Variable storage - get string variable */
int QB_GetVariableString(const std::string &name, std::string &value) {
    QB_Variable *var = find_variable(name);
    if (!var) {
        return QB_ERR_VAR_REQUIRED;
    }

    if (var->type != QB_TYPE_STRING) {
        return QB_ERR_TYPE_MISMATCH;
    }

    value = var->value.as_string;
    return QB_OK;
}
