#include "qbx_string.hpp"

#include <string>

namespace QBX {
    namespace String {

        DString Space(int64_t n) {
            return DString(std::string(static_cast<std::size_t>(n), ' '));
        }

    } // namespace String
} // namespace QBX
