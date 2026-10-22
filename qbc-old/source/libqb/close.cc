/**
 * close.cc - QB_Close statement
 */

#include "libqb.h"
#include <stdio.h>

/* QB_Close - Close a file (or all files if file_number is 0)
 * file_number: QBASIC file number (1-255), or 0 to close all files
 * Returns: 0 on success, -1 on error
 */
int QB_Close(int file_number) {
    /* Close all files if file_number is 0 */
    if (file_number == 0) {
        for (int i = 1; i < 256; i++) {
            if (g_rt.file_descriptors[i] != NULL) {
                fclose(g_rt.file_descriptors[i]);
                g_rt.file_descriptors[i] = NULL;
            }
        }
        return 0; /* Success */
    }

    /* Validate file number */
    if (file_number < 1 || file_number > 255) {
        return -1; /* Bad file number */
    }

    /* Check if file is open */
    if (g_rt.file_descriptors[file_number] == NULL) {
        return -1; /* Bad file number (not open) */
    }

    /* Close the file */
    fclose(g_rt.file_descriptors[file_number]);
    g_rt.file_descriptors[file_number] = NULL;
    return 0; /* Success */
}
