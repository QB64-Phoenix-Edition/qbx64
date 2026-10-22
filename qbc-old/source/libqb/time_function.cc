/**
 * time_function.cc - QB_TIME function
 */

#include "libqb.h"
#include <time.h>

std::string QB_TIME(void) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%H:%M:%S", tm_info);
    return std::string(buffer);
}
