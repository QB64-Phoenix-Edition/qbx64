#include "qbx_string.hpp"

#include <cstdint>
#include <string_view>

namespace QBC {
    namespace String {

        int32_t Compare(std::string_view a, std::string_view b) {
            if (a < b) {
                return -1;
            }
            if (a > b) {
                return 1;
            }
            return 0;
        }

    } // namespace String
} // namespace QBC
