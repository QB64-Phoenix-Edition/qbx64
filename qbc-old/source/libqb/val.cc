/**
 * val.cc - QB_VAL function
 */

#include "libqb.h"
#include <stdlib.h>

qb_double QB_VAL(const std::string &str) {
    return strtod(str.c_str(), NULL);
}
