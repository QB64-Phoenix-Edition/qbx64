#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Cls(uint32_t color, int32_t method) {
        (void)method;
        if (!m_active)
            return;
        BeginTextureMode(GraphicsInternal::g_screenTarget);
        ClearBackground(GetColor(color));
        EndTextureMode();
    }

} // namespace QBC
