/**
 * open.cc - QB_Open statement
 */

#include "libqb.h"
#include <stdio.h>
#include <string.h>

/* QB_Open - Open a file with specified mode
 * file_number: QBASIC file number (1-255)
 * filename: Path to the file
 * mode: QBASIC mode string ("INPUT", "OUTPUT", "APPEND", "RANDOM", "BINARY")
 * Returns: 0 on success, -1 on error
 */
int QB_Open(int file_number, const char *filename, const char *mode) {
    /* Validate file number */
    if (file_number < 1 || file_number > 255) {
        return -1; /* Bad file number */
    }

    /* Check if file is already open */
    if (g_rt.file_descriptors[file_number] != NULL) {
        return -1; /* File already open */
    }

    /* Map QBASIC mode to C fopen mode */
    const char *fopen_mode;
    if (strcmp(mode, "INPUT") == 0) {
        fopen_mode = "r";
    } else if (strcmp(mode, "OUTPUT") == 0) {
        fopen_mode = "w";
    } else if (strcmp(mode, "APPEND") == 0) {
        fopen_mode = "a";
    } else if (strcmp(mode, "RANDOM") == 0) {
        fopen_mode = "r+b"; /* Read/write binary for random access */
    } else if (strcmp(mode, "BINARY") == 0) {
        fopen_mode = "rb+"; /* Read/write binary */
    } else {
        return -1; /* Bad file mode */
    }

    /* Open the file */
    FILE *fp = fopen(filename, fopen_mode);
    if (fp == NULL) {
        return -1; /* File not found or permission denied */
    }

    /* Store file descriptor */
    g_rt.file_descriptors[file_number] = fp;
    return 0; /* Success */
}
