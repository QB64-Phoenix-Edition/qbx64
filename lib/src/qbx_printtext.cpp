#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::PrintText(const char *text, int32_t x, int32_t y, uint32_t color) {
        if (!m_active || !text)
            return;
        BeginTextureMode(GraphicsInternal::g_screenTarget);
        DrawText(text, x, y, 16, GetQbcColor(color));
        EndTextureMode();
    }

} // namespace QBC
