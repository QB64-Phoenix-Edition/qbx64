#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {

    int32_t DString::Asc(std::string_view s, int64_t pos) {
        if (pos < 1 || pos > static_cast<int64_t>(s.size()))
            return 0;
        return static_cast<uint8_t>(s[static_cast<std::size_t>(pos - 1)]);
    }

} // namespace QBC
