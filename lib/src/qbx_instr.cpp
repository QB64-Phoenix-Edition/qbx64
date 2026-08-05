#include "qbx_string.hpp"

#include <string_view>

namespace QBC {

    int64_t DString::InStr(int64_t start, std::string_view haystack, std::string_view needle) {
        if (start <= 0)
            start = 1;
        if (start > static_cast<int64_t>(haystack.size()))
            return 0;

        std::size_t pos = haystack.find(needle, static_cast<std::size_t>(start - 1));
        return pos != std::string::npos ? static_cast<int64_t>(pos) + 1 : 0;
    }

    int64_t DString::InStr(std::string_view haystack, std::string_view needle) {
        return InStr(1, haystack, needle);
    }

} // namespace QBC
