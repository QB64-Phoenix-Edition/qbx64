#include "qbx_string.hpp"

#include <string>
#include <string_view>

namespace QBX {

    DString DString::UCase(std::string_view s) {
        return DString(QBX::String::ToUpper(s));
    }

    DString DString::LCase(std::string_view s) {
        return DString(QBX::String::ToLower(s));
    }

} // namespace QBX
