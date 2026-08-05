#include "qbx_string.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    DString func_inkey() {
        const int32_t codepoint = GetCharPressed();
        if (codepoint > 0 && codepoint <= 127) {
            return DString(std::string(1, static_cast<char>(codepoint)));
        }
        return DString("");
    }

} // namespace QBC
