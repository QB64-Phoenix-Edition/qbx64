#include "qbx_console.hpp"
#include "qbx_input_state.hpp"
#include "qbx_string.hpp"

#include <string>

namespace QBC {
    namespace Input {

        DString Inkey() {
            if (Console::IsActive()) {
                const int32_t codepoint = Console::ReadChar();
                if (codepoint > 0 && codepoint <= 127) {
                    return DString(std::string(1, static_cast<char>(codepoint)));
                }
                return DString("");
            }
            const int32_t codepoint = InputState::CharPressed();
            if (codepoint > 0 && codepoint <= 127) {
                return DString(std::string(1, static_cast<char>(codepoint)));
            }
            return DString("");
        }

    } // namespace Input
} // namespace QBC
