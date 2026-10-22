/**
 * date.cc - QB_DATE function
 */

#include "libqb.h"
#include <time.h>

std::string QB_DATE(void) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%m-%d-%Y", tm_info);
    return std::string(buffer);
}
