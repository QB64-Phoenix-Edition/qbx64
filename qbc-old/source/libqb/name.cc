/**
 * name.cc - QB_Name statement
 */

#include "libqb.h"

/* QB_Name - Rename a file
 * oldname: Old filename
 * newname: New filename
 * Returns: 0 on success, -1 on error
 */
int QB_Name(const char *oldname, const char *newname) {
    if (rename(oldname, newname) != 0) {
        return -1; /* Error */
    }
    return 0; /* Success */
}
