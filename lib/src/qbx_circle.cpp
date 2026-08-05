#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Circle(double x, double y, double r, uint32_t color, double start, double end, double aspect, int32_t flags) {
        (void)start;
        (void)end;
        (void)aspect;
        if (!m_active)
            return;
        BeginTextureMode(GraphicsInternal::g_screenTarget);
        if (flags & 4) {
            DrawCircle(static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<float>(r), GetColor(color));
        } else {
            DrawCircleLines(static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<float>(r), GetColor(color));
        }
        EndTextureMode();
    }

} // namespace QBC
