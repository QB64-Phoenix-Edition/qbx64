/**
 * chr.cc - QB_CHR function
 */

#include "libqb.h"

std::string QB_CHR(qb_int64 code) {
    if (code < 0 || code > 255) {
        return "";
    }
    return std::string(1, (char)code);
}
