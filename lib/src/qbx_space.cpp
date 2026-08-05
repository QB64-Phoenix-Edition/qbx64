#include "qbx_string.hpp"

#include <string>

namespace QBC {

    DString func_space(int32_t n) {
        return DString(std::string(static_cast<std::size_t>(n), ' '));
    }

} // namespace QBC
