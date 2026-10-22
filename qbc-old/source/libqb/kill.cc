/**
 * kill.cc - QB_Kill statement
 */

#include "libqb.h"

/* QB_Kill - Delete a file
 * filename: Path to the file to delete
 * Returns: 0 on success, -1 on error
 */
int QB_Kill(const char *filename) {
    if (remove(filename) != 0) {
        return -1; /* Error */
    }
    return 0; /* Success */
}
