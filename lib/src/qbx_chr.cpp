#include "qbx_string.hpp"

#include <string>

namespace QBC {

    DString DString::Chr(int32_t code) {
        char c = static_cast<char>(code);
        return DString(&c, 1);
    }

    namespace String {

        std::string Chr(int32_t code) {
            char c = static_cast<char>(code);
            return std::string(1, c);
        }

    } // namespace String

} // namespace QBC
