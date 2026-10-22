/**
 * mid_function.cc - QB_MID function
 */

#include "libqb.h"

std::string QB_MID(const std::string &str, qb_int64 start, qb_int64 count) {
    if (start < 1)
        start = 1;
    if (start > (qb_int64)str.length()) {
        return "";
    }

    size_t pos = start - 1; // QBASIC is 1-based
    size_t remaining = str.length() - pos;

    if (count < 0)
        count = 0;
    if (count > (qb_int64)remaining)
        count = remaining;

    return str.substr(pos, count);
}
