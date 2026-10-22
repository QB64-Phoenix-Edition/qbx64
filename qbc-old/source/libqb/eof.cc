/**
 * eof.cc - QB_EOF function
 */

#include "libqb.h"
#include <stdio.h>

/* QB_EOF - Check if end of file has been reached
 * file_number: QBASIC file number (1-255)
 * Returns: -1 (true) if at EOF, 0 (false) if not at EOF
 * Note: QBASIC EOF returns -1 for both EOF and error conditions
 */
int QB_EOF(int file_number) {
    /* Validate file number */
    if (file_number < 1 || file_number > 255) {
        return -1; /* Bad file number */
    }

    /* Check if file is open */
    FILE *fp = g_rt.file_descriptors[file_number];
    if (fp == NULL) {
        return -1; /* Bad file number (not open) */
    }

    /* Check if at end of file */
    int current_char = fgetc(fp);
    if (current_char == EOF) {
        return -1; /* At EOF */
    }

    /* Not at EOF, put the character back */
    ungetc(current_char, fp);
    return 0; /* Not at EOF */
}
