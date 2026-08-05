#include "qbx_string.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace QBC {

    DString DString::UCase(std::string_view s) {
        std::string data(s);
        std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::toupper(c); });
        return DString(data);
    }

    DString DString::LCase(std::string_view s) {
        std::string data(s);
        std::transform(data.begin(), data.end(), data.begin(), [](unsigned char c) { return (unsigned char)std::tolower(c); });
        return DString(data);
    }

} // namespace QBC
