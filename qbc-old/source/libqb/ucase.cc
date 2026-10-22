/**
 * ucase.cc - QB_UCASE function
 */

#include "libqb.h"
#include <ctype.h>

std::string QB_UCASE(const std::string &str) {
    std::string result = str;
    for (char &c : result) {
        c = toupper((unsigned char)c);
    }
    return result;
}
