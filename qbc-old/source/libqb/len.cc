/**
 * len.cc - QB_LEN function
 */

#include "libqb.h"

qb_int64 QB_LEN(const std::string &str) {
    return str.length();
}
