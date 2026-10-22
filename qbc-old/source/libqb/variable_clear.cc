/**
 * variable_clear.cc - Variable storage - clear all variables
 */

#include "libqb.h"
#include <stdlib.h>

/* External helper function */
extern void free_variable(QB_Variable *var);

/* Variable storage - clear all variables */
void QB_ClearAllVariables(void) {
    if (!g_rt.variables) {
        return;
    }

    for (int i = 0; i < g_rt.max_variables; i++) {
        QB_Variable *var = &g_rt.variables[i];
        // Save the next pointer before clearing the base variable
        QB_Variable *next = var->next;
        
        // Clear the base variable first (it's part of the array, don't free it)
        free_variable(var);
        var->next = NULL;
        
        // Now free any chained variables
        while (next != NULL) {
            QB_Variable *temp = next->next;
            free_variable(next);
            free(next);
            next = temp;
        }
    }

    free(g_rt.variables);
    g_rt.variables = NULL;
    g_rt.num_variables = 0;
    g_rt.max_variables = 0;
}
