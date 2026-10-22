/**
 * oct.cc - QB_OCT function
 */

#include "libqb.h"
#include <stdio.h>

std::string QB_OCT(qb_int64 value) {
    char buffer[64];
    /* QBASIC OCT$ treats negative numbers as two's complement */
    /* For 64-bit integers, this means 22 octal digits maximum */
    snprintf(buffer, sizeof(buffer), "%llo", (unsigned long long)value);
    return std::string(buffer);
}
