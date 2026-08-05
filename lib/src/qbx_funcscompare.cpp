#include "qbx_string.hpp"

#include <string_view>

namespace QBC {

    int64_t funcscompare(std::string_view a, std::string_view b) {
        if (a == b)
            return 0;
        return (a < b) ? -1 : 1;
    }

} // namespace QBC
