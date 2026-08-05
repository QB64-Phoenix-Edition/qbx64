#include "qbx_string.hpp"

#include <string>
#include <string_view>

namespace QBC {

    DString DString::Right(std::string_view s, int64_t count) {
        if (count <= 0)
            return {};
        if (count >= static_cast<int64_t>(s.size()))
            return DString(std::string(s));
        return DString(std::string(s.substr(s.size() - static_cast<std::size_t>(count))));
    }

} // namespace QBC
