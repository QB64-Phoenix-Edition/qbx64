/**
 * str_function.cc - QB_STR function
 */

#include "libqb.h"
#include <stdio.h>

std::string QB_STR(qb_double value) {
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%.15g", value);
    return std::string(buffer);
}
