/**
 * free_variable.cc - Free a variable and its resources
 */

#include "libqb.h"
#include <stdlib.h>

/* Free a variable and its resources */
void free_variable(QB_Variable *var) {
    if (!var) {
        return;
    }

    if (var->name.empty()) {
        // std::string handles its own memory
    }

    if (var->is_array) {
        if (var->dim_sizes) {
            free(var->dim_sizes);
            var->dim_sizes = NULL;
        }

        if (var->array_data) {
            /* Free string data in array if needed */
            if (var->type == QB_TYPE_STRING) {
                int total_elements = 1;
                for (int i = 0; i < var->dimensions; i++) {
                    total_elements *= var->dim_sizes[i];
                }
                for (int i = 0; i < total_elements; i++) {
                    // std::string handles its own memory
                }
            }
            free(var->array_data);
            var->array_data = NULL;
        }
    }
}
