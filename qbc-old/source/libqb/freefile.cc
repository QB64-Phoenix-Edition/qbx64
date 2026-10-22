/**
 * freefile.cc - QB_FreeFile function
 */

#include "libqb.h"

/* QB_FreeFile - Returns next available file number
 * Returns: File number (1-255) on success, -1 if none available
 */
int QB_FreeFile(void) {
    /* File numbers 1-255 are valid (0 is unused) */
    for (int i = 1; i <= 255; i++) {
        if (g_rt.file_descriptors[i] == NULL) {
            return i; /* Found available file number */
        }
    }
    return -1; /* No available file numbers */
}
