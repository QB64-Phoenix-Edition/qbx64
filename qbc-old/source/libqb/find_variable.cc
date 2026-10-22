/**
 * find_variable.cc - Find a variable in the hash table
 */

#include "libqb.h"

/* External hash function */
extern unsigned int hash_variable_name(const std::string &name);

/* Find a variable in the hash table */
QB_Variable *find_variable(const std::string &name) {
    if (!g_rt.variables || name.empty()) {
        return NULL;
    }

    unsigned int hash = hash_variable_name(name);
    QB_Variable *var = &g_rt.variables[hash];

    /* Follow collision chain */
    while (var != NULL) {
        if (var->name == name) {
            return var;
        }
        var = var->next;
    }

    return NULL;
}
