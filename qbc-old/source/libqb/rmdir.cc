/**
 * rmdir.cc - QB_RMDir statement
 */

#include "libqb.h"
#ifdef _WIN32
#    include <direct.h>
#else
#    include <unistd.h>
#endif

/* QB_RMDir - Remove an empty directory
 * pathname: Path to the directory to remove
 * Returns: 0 on success, -1 on error
 */
int QB_RMDir(const char *pathname) {
#ifdef _WIN32
    if (_rmdir(pathname) != 0) {
        return -1; /* Error */
    }
#else
    if (rmdir(pathname) != 0) {
        return -1; /* Error */
    }
#endif
    return 0; /* Success */
}
