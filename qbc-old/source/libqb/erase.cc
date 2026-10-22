/**
 * erase.cc - QB_Erase statement
 */

#include "libqb.h"

/* QB_Erase - Erase/clear an array
 * array_name: Name of the array to erase
 * Resets array elements to zero or empty strings
 */
void QB_Erase(const std::string &array_name) {
    /* Look up the array in the variable table */
    for (int i = 0; i < g_rt.num_variables; i++) {
        if (g_rt.variables[i].name == array_name) {
            /* Reset the variable to default value */
            if (g_rt.variables[i].type == QB_TYPE_I8) {
                g_rt.variables[i].value.as_int64 = 0;
            } else if (g_rt.variables[i].type == QB_TYPE_R8) {
                g_rt.variables[i].value.as_double = 0.0;
            } else if (g_rt.variables[i].type == QB_TYPE_STRING) {
                g_rt.variables[i].value.as_string = "";
            }
            return;
        }
    }
    /* Array not found - this is acceptable in QBASIC */
}
