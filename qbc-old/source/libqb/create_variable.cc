/**
 * create_variable.cc - Create a new variable in the hash table
 */

#include "libqb.h"
#include <stdlib.h>

/* External hash function */
extern unsigned int hash_variable_name(const std::string &name);

#define VARIABLE_HASH_TABLE_SIZE 256

/* Create a new variable in the hash table */
QB_Variable *create_variable(const std::string &name, int type) {
    if (!g_rt.variables) {
        /* Initialize hash table */
        g_rt.max_variables = VARIABLE_HASH_TABLE_SIZE;
        g_rt.variables = (QB_Variable *)calloc(g_rt.max_variables, sizeof(QB_Variable));
        if (!g_rt.variables) {
            return NULL;
        }
    }

    unsigned int hash = hash_variable_name(name);
    QB_Variable *var = &g_rt.variables[hash];

    /* Check if bucket is empty */
    if (var->name.empty()) {
        var->name = name;
        var->type = type;
        var->is_array = false;
        var->dimensions = 0;
        var->dim_sizes = NULL;
        var->array_data = NULL;
        var->next = NULL;
        g_rt.num_variables++;
        return var;
    }

    /* Follow collision chain to find empty slot */
    while (var->next != NULL) {
        var = var->next;
    }

    /* Create new variable at end of chain */
    QB_Variable *new_var = (QB_Variable *)calloc(1, sizeof(QB_Variable));
    if (!new_var) {
        return NULL;
    }

    new_var->name = name;
    new_var->type = type;
    new_var->is_array = false;
    new_var->dimensions = 0;
    new_var->dim_sizes = NULL;
    new_var->array_data = NULL;
    new_var->next = NULL;

    var->next = new_var;
    g_rt.num_variables++;
    return new_var;
}
