/**
 * string_function.cc - QB_STRING function
 */

#include "libqb.h"

std::string QB_STRING(qb_int64 count, qb_int64 code) {
    if (count < 0)
        count = 0;
    if (count > 32767)
        count = 32767; /* QBASIC limit */

    if (code < 0 || code > 255) {
        return "";
    }
    return std::string(count, (char)code);
}
