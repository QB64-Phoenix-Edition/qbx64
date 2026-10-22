/**
 * seek.cc - QB_SEEK function
 */

#include "libqb.h"
#include <stdio.h>

/* QB_SEEK - Return current file position (next read/write position)
 * file_number: QBASIC file number (1-255)
 * Returns: Current position (1-based), or 0 on error
 */
qb_int64 QB_SEEK(int file_number) {
    /* Validate file number */
    if (file_number < 1 || file_number > 255) {
        return 0; /* Bad file number */
    }

    /* Check if file is open */
    FILE *fp = g_rt.file_descriptors[file_number];
    if (fp == NULL) {
        return 0; /* Bad file number (not open) */
    }

    /* Get current position */
    long current_pos = ftell(fp);
    if (current_pos < 0) {
        return 0; /* Error */
    }

    /* QBASIC SEEK returns 1-based position */
    return (qb_int64)(current_pos + 1);
}
