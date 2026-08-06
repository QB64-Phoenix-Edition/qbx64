#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

namespace QBC {

    void Console::Locate(int32_t row, int32_t col, int32_t visible) {
        if (Graphics::IsActive()) {
            Graphics::Locate(row, col, visible);
        }
    }

} // namespace QBC
