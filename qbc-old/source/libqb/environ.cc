/**
 * environ.cc - QB_ENVIRON function
 */

#include "libqb.h"
#include <stdlib.h>
#include <string.h>

extern char **environ; /* Access to environment variables */

/* QB_ENVIRON - Get environment variable value
 * expr: Environment variable name (string) or index (numeric)
 *
 * If expr is a string: Returns the value of the environment variable
 * If expr is a number: Returns the nth environment variable in "VAR=value"
 * format
 */
std::string QB_ENVIRON(const std::string &expr) {
    /* Check if expr is a number (for numeric index) */
    int index = atoi(expr.c_str());

    if (index > 0 && !expr.empty() && expr[0] >= '0' && expr[0] <= '9') {
        /* Numeric index: return nth environment variable */
        int i = 1;
        char **env = environ;

        while (env && *env && i < index) {
            env++;
            i++;
        }

        if (env && *env) {
            return std::string(*env);
        } else {
            return "";
        }
    } else {
        /* String: get environment variable value */
        const char *value = getenv(expr.c_str());
        if (value) {
            return std::string(value);
        } else {
            return "";
        }
    }
}
