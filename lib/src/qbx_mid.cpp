#include "qbx_string.hpp"

#include <string>
#include <string_view>

namespace QBC {

    DString DString::Mid(std::string_view s, int64_t start, int64_t count) {
        if (start <= 0)
            start = 1;
        if (start > static_cast<int64_t>(s.size()))
            return DString();
        std::size_t sub_start = static_cast<std::size_t>(start - 1);
        if (count < 0)
            return DString(std::string(s.substr(sub_start)));
        return DString(std::string(s.substr(sub_start, static_cast<std::size_t>(count))));
    }

} // namespace QBC
