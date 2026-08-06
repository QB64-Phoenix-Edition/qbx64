#include "qbx_string.hpp"

#include <string_view>

namespace QBC {

    int32_t func__strcmp(std::string_view a, std::string_view b) {
        if (a < b) {
            return -1;
        }
        if (a > b) {
            return 1;
        }
        return 0;
    }

} // namespace QBC
