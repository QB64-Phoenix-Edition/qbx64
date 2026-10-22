/**
 * space.cc - QB_SPACE function
 */

#include "libqb.h"

std::string QB_SPACE(qb_int64 count) {
    if (count < 0)
        count = 0;
    if (count > 32767)
        count = 32767; /* QBASIC limit */
    return std::string(count, ' ');
}
