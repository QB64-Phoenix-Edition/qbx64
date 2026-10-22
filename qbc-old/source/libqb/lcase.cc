/**
 * lcase.cc - QB_LCASE function
 */

#include "libqb.h"
#include <ctype.h>

std::string QB_LCASE(const std::string &str) {
    std::string result = str;
    for (char &c : result) {
        c = tolower((unsigned char)c);
    }
    return result;
}
