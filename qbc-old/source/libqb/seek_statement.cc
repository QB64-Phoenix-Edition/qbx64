/**
 * seek_statement.cc - QB_Seek statement
 */

#include "libqb.h"
#include <stdio.h>

/* QB_Seek - Set file position for next read/write operation
 * file_number: QBASIC file number (1-255)
 * position: Position to seek to (1-based)
 * Note: QBASIC SEEK uses 1-based positioning
 */
void QB_Seek(int file_number, qb_int64 position) {
    /* Validate file number */
    if (file_number < 1 || file_number > 255) {
        return; /* Bad file number - silently ignore */
    }

    /* Check if file is open */
    FILE *fp = g_rt.file_descriptors[file_number];
    if (fp == NULL) {
        return; /* Bad file number (not open) - silently ignore */
    }

    /* Convert 1-based position to 0-based for fseek */
    long seek_pos = (long)(position - 1);
    if (seek_pos < 0) {
        seek_pos = 0;
    }

    /* Seek to position */
    fseek(fp, seek_pos, SEEK_SET);
}
