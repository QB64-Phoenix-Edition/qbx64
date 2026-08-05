#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::PSet(float x, float y, uint32_t color, int32_t flags) {
        (void)flags;
        if (!m_active)
            return;
        BeginTextureMode(GraphicsInternal::g_screenTarget);
        DrawPixel(static_cast<int32_t>(x), static_cast<int32_t>(y), GetColor(color));
        EndTextureMode();
    }

} // namespace QBC
