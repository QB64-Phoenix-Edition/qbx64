/**
 * instr.cc - QB_INSTR function
 */

#include "libqb.h"

qb_int64 QB_INSTR(const std::string &str, const std::string &search) {
    if (str.empty() || search.empty()) {
        return 0;
    }

    size_t pos = str.find(search);
    if (pos == std::string::npos) {
        return 0;
    }
    return (qb_int64)pos + 1; /* QBASIC is 1-based */
}
