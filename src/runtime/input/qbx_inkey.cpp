// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "console/qbx_console.hpp"
#include "qbx_input_state.hpp"
#include "string/qbx_string.hpp"

#include <string>

namespace QBX {
    namespace Input {

        DString Inkey() {
            int32_t codepoint = Console::ReadChar();
            if (codepoint >= 0) {
                if (codepoint == 0) {
                    const int32_t ext = Console::ReadChar();
                    if (ext >= 0) {
                        std::string pair(2, '\0');
                        pair[1] = static_cast<char>(ext & 0xFF);
                        return DString(pair.data(), 2);
                    }
                    return DString("");
                }
                return DString(std::string(1, static_cast<char>(codepoint & 0xFF)));
            }
            return InputState::Inkey();
        }

    } // namespace Input
} // namespace QBX
