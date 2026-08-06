#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

namespace QBC {

    int32_t Console::Width() {
        if (!Graphics::IsActive()) {
            return 80;
        }
        if (Graphics::IsTextMode()) {
            return Graphics::GetWidth();
        }
        return Graphics::GetWidth() / CellWidth;
    }

    int32_t Console::Height() {
        if (!Graphics::IsActive()) {
            return 25;
        }
        if (Graphics::IsTextMode()) {
            return Graphics::GetHeight();
        }
        return Graphics::GetHeight() / CellHeight;
    }

} // namespace QBC
