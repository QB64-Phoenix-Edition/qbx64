/**
 * variable_set.cc - Variable storage - set functions
 */

#include "libqb.h"

/* External helper functions */
extern QB_Variable *find_variable(const std::string &name);
extern QB_Variable *create_variable(const std::string &name, int type);

/* Variable storage - set integer variable */
int QB_SetVariableInt(const std::string &name, qb_int64 value) {
    QB_Variable *var = find_variable(name);
    if (!var) {
        var = create_variable(name, QB_TYPE_I8);
        if (!var) {
            return QB_ERR_OUT_OF_MEMORY;
        }
    }

    /* std::string handles its own memory */
    var->type = QB_TYPE_I8;
    var->value.as_int64 = value;
    return QB_OK;
}

/* Variable storage - set double variable */
int QB_SetVariableDouble(const std::string &name, qb_double value) {
    QB_Variable *var = find_variable(name);
    if (!var) {
        var = create_variable(name, QB_TYPE_R8);
        if (!var) {
            return QB_ERR_OUT_OF_MEMORY;
        }
    }

    /* std::string handles its own memory */
    var->type = QB_TYPE_R8;
    var->value.as_double = value;
    return QB_OK;
}

/* Variable storage - set string variable */
int QB_SetVariableString(const std::string &name, const std::string &value) {
    QB_Variable *var = find_variable(name);
    if (!var) {
        var = create_variable(name, QB_TYPE_STRING);
        if (!var) {
            return QB_ERR_OUT_OF_MEMORY;
        }
    }

    var->type = QB_TYPE_STRING;
    var->value.as_string = value;

    return QB_OK;
}
