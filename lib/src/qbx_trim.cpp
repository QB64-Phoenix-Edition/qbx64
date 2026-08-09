#include "qbx_string.hpp"

#include <string>
#include <string_view>

namespace QBX {

    DString DString::LTrim(std::string_view s) {
        auto v = QBX::String::LeftTrim(s);
        return DString(v.data(), static_cast<int64_t>(v.size()));
    }

    DString DString::RTrim(std::string_view s) {
        auto v = QBX::String::RightTrim(s);
        return DString(v.data(), static_cast<int64_t>(v.size()));
    }

    DString DString::Trim(std::string_view s) {
        auto v = QBX::String::Trim(s);
        return DString(v.data(), static_cast<int64_t>(v.size()));
    }

} // namespace QBX
