/**
 * lof.cc - QB_LOF function
 */

#include "libqb.h"
#include <stdio.h>

/* QB_LOF - Return length of file in bytes
 * file_number: QBASIC file number (1-255)
 * Returns: File length in bytes, or -1 on error
 */
qb_int64 QB_LOF(int file_number) {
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

    /* Seek to end to get file size */
    if (fseek(fp, 0, SEEK_END) != 0) {
        return -1; /* Error */
    }

    long file_size = ftell(fp);
    if (file_size < 0) {
        return -1; /* Error */
    }

    /* Restore original position */
    if (fseek(fp, current_pos, SEEK_SET) != 0) {
        return -1; /* Error restoring position */
    }

    return (qb_int64)file_size;
}
