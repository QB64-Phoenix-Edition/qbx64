/**
 * right.cc - QB_RIGHT function
 */

#include "libqb.h"

std::string QB_RIGHT(const std::string &str, qb_int64 count) {
    if (count < 0)
        count = 0;
    if (count > (qb_int64)str.length())
        count = str.length();
    return str.substr(str.length() - count);
}
