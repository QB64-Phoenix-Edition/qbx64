/**
 * mkdir.cc - QB_MKDir statement
 */

#include "libqb.h"
#ifdef _WIN32
#    include <direct.h>
#else
#    include <sys/stat.h>
#endif

/* QB_MKDir - Create a directory
 * pathname: Path to the directory to create
 * Returns: 0 on success, -1 on error
 */
int QB_MKDir(const char *pathname) {
#ifdef _WIN32
    if (_mkdir(pathname) != 0) {
        return -1; /* Error */
    }
#else
    if (mkdir(pathname, 0755) != 0) {
        return -1; /* Error */
    }
#endif
    return 0; /* Success */
}
