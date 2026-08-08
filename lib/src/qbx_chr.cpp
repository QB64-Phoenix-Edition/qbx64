#include "qbx_string.hpp"

#include <string>

namespace QBX {

    DString DString::Chr(int64_t code) {
        char c = static_cast<char>(code);
        return DString(&c, 1);
    }

    namespace String {

        std::string Chr(int64_t code) {
            char c = static_cast<char>(code);
            return std::string(1, c);
        }

    } // namespace String

} // namespace QBX
