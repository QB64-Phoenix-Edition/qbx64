#include "qbx_string.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace QBC {

    DString DString::LTrim(std::string_view s) {
        std::string data(s);
        data.erase(data.begin(), std::find_if(data.begin(), data.end(), [](unsigned char ch) { return !std::isspace(ch); }));
        return DString(data);
    }

    DString DString::RTrim(std::string_view s) {
        std::string data(s);
        data.erase(std::find_if(data.rbegin(), data.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(), data.end());
        return DString(data);
    }

    DString DString::Trim(std::string_view s) {
        return RTrim(LTrim(s));
    }

} // namespace QBC
