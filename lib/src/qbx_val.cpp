#include "qbx_string.hpp"

#include <string>
#include <string_view>

namespace QBX {

    double DString::Val(std::string_view s) {
        try {
            return std::stod(std::string(s));
        } catch (...) {
            return 0.0;
        }
    }

} // namespace QBX
