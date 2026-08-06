#include "qbx_input_state.hpp"
#include "qbx_string.hpp"

namespace QBC {

    DString func_inkey() {
        const int32_t codepoint = InputState::CharPressed();
        if (codepoint > 0 && codepoint <= 127) {
            return DString(std::string(1, static_cast<char>(codepoint)));
        }
        return DString("");
    }

} // namespace QBC
