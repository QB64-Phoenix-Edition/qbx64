/**
 * chdir.cc - QB_ChDir statement
 */

#include "libqb.h"
#ifdef _WIN32
#    include <direct.h>
#else
#    include <unistd.h>
#endif

/* QB_ChDir - Change current directory
 * pathname: Path to the directory to change to
 * Returns: 0 on success, -1 on error
 */
int QB_ChDir(const char *pathname) {
#ifdef _WIN32
    if (_chdir(pathname) != 0) {
        return -1; /* Error */
    }
#else
    if (chdir(pathname) != 0) {
        return -1; /* Error */
    }
#endif
    return 0; /* Success */
}
