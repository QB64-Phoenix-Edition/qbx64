/**
 * ltrim.cc - QB_LTRIM function
 */

#include "libqb.h"

std::string QB_LTRIM(const std::string &str) {
    size_t start = str.find_first_not_of(" \t");
    if (start == std::string::npos) {
        return "";
    }
    return str.substr(start);
}
