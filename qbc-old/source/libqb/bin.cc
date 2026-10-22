/**
 * bin.cc - QB_BIN function
 */

#include "libqb.h"

std::string QB_BIN(qb_int64 value) {
    /* QBASIC BIN$ treats negative numbers as two's complement */
    /* For 64-bit integers, this means 64 binary digits maximum */
    unsigned long long val = (unsigned long long)value;
    char buffer[65];

    /* Find first set bit to avoid leading zeros */
    if (val == 0) {
        return "0";
    }

    int first_bit = 63;
    while (first_bit >= 0 && !(val & (1ULL << first_bit))) {
        first_bit--;
    }

    /* Convert to binary string - write from beginning of buffer */
    for (int i = first_bit; i >= 0; i--) {
        buffer[first_bit - i] = (val & (1ULL << i)) ? '1' : '0';
    }

    return std::string(buffer, first_bit + 1);
}
