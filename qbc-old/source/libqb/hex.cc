/**
 * hex.cc - QB_HEX function
 */

#include "libqb.h"
#include <stdio.h>

std::string QB_HEX(qb_int64 value) {
    char buffer[64];
    /* QBASIC HEX$ treats negative numbers as two's complement */
    /* For 64-bit integers, this means 16 hex digits maximum */
    snprintf(buffer, sizeof(buffer), "%llX", (unsigned long long)value);
    return std::string(buffer);
}
