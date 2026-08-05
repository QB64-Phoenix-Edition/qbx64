#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

namespace QBC {

    int32_t Console::Width() {
        return Graphics::IsActive() ? Graphics::GetWidth() / CellWidth : 80;
    }

    int32_t Console::Height() {
        return Graphics::IsActive() ? Graphics::GetHeight() / CellHeight : 25;
    }

} // namespace QBC
