#include "qbx_string.hpp"

#include <string>

namespace QBC {
    namespace String {

        DString Space(int64_t n) {
            return DString(std::string(static_cast<std::size_t>(n), ' '));
        }

    } // namespace String
} // namespace QBC
