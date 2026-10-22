/**
 * rtrim.cc - QB_RTRIM function
 */

#include "libqb.h"

std::string QB_RTRIM(const std::string &str) {
    size_t end = str.find_last_not_of(" \t");
    if (end == std::string::npos) {
        return "";
    }
    return str.substr(0, end + 1);
}
