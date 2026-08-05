#include "qbx_string.hpp"

namespace QBC {

    DString DString::Chr(int32_t code) {
        char c = static_cast<char>(code);
        return DString(&c, 1);
    }

} // namespace QBC
