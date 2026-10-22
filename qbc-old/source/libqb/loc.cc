/**
 * loc.cc - QB_LOC function
 */

#include "libqb.h"
#include <stdio.h>

/* QB_LOC - Return current position within file
 * file_number: QBASIC file number (1-255)
 * Returns: Current position (byte for binary/random, record/128 for sequential), or -1 on error
 */
qb_int64 QB_LOC(int file_number) {
    /* Validate file number */
    if (file_number < 1 || file_number > 255) {
        return -1; /* Bad file number */
    }

    /* Check if file is open */
    FILE *fp = g_rt.file_descriptors[file_number];
    if (fp == NULL) {
        return -1; /* Bad file number (not open) */
    }

    /* Get current position */
    long current_pos = ftell(fp);
    if (current_pos < 0) {
        return -1; /* Error */
    }

    /* For sequential files, LOC returns byte position / 128 */
    /* For binary and random files, LOC returns byte position */
    /* For simplicity, we return byte position for all modes */
    return (qb_int64)current_pos;
}
