/**
 * variable_delete.cc - Variable storage - delete variable
 */

#include "libqb.h"
#include <stdlib.h>
#include <string.h>

/* External helper functions */
extern unsigned int hash_variable_name(const std::string &name);
extern QB_Variable *find_variable(const std::string &name);
extern void free_variable(QB_Variable *var);

/* Variable storage - delete variable */
int QB_DeleteVariable(const std::string &name) {
    if (name.empty()) {
        return QB_ERR_ILLEGAL_FC;
    }

    if (!g_rt.variables) {
        return QB_OK; /* Nothing to delete */
    }

    unsigned int hash = hash_variable_name(name);
    QB_Variable *var = &g_rt.variables[hash];
    QB_Variable *prev = NULL;

    while (var != NULL) {
        if (var->name == name) {
            /* Found the variable, remove it from chain */
            if (prev == NULL) {
                /* First in bucket */
                if (var->next == NULL) {
                    /* Only variable in bucket, just free it and reset to default */
                    free_variable(var);
                    /* Manually reset each field to default value */
                    var->name.clear();
                    var->type = 0;
                    var->is_array = false;
                    var->dimensions = 0;
                    var->dim_sizes = NULL;
                    var->array_data = NULL;
                    var->next = NULL;
                    /* Reset value union */
                    var->value.as_int64 = 0;
                } else {
                    /* Move next variable into this slot by manually copying fields */
                    QB_Variable *next = var->next;
                    free_variable(var);
                    /* Manually copy each field */
                    var->name = next->name;
                    var->type = next->type;
                    var->is_array = next->is_array;
                    var->dimensions = next->dimensions;
                    var->dim_sizes = next->dim_sizes;
                    var->array_data = next->array_data;
                    var->next = next->next;
                    /* Copy value based on type */
                    if (next->type == QB_TYPE_STRING) {
                        var->value.as_string = next->value.as_string;
                    } else if (next->type == QB_TYPE_R8 || next->type == QB_TYPE_R4) {
                        var->value.as_double = next->value.as_double;
                    } else {
                        var->value.as_int64 = next->value.as_int64;
                    }
                    /* Clear the next variable's fields to prevent double-free */
                    next->name.clear();
                    next->dim_sizes = NULL;
                    next->array_data = NULL;
                    free(next);
                }
            } else {
                /* Middle or end of chain */
                prev->next = var->next;
                free_variable(var);
                free(var);
            }
            g_rt.num_variables--;
            return QB_OK;
        }
        prev = var;
        var = var->next;
    }

    return QB_OK; /* Variable not found, that's OK */
}
