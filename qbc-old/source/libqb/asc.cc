/**
 * asc.cc - QB_ASC function
 */

#include "libqb.h"

qb_int64 QB_ASC(const std::string &str) {
    if (str.empty()) {
        return 0; /* QBASIC returns "Illegal function call" for empty string */
    }
    return (qb_int64)(unsigned char)str[0];
}
