#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style, uint32_t pattern, int32_t flags) {
        (void)style;
        (void)pattern;
        if (!m_active)
            return;
        BeginTextureMode(GraphicsInternal::g_screenTarget);
        if (flags & 1) {     // B
            if (flags & 2) { // BF
                DrawRectangle(static_cast<int32_t>(x1), static_cast<int32_t>(y1), static_cast<int32_t>(x2 - x1), static_cast<int32_t>(y2 - y1),
                              GetColor(color));
            } else {
                DrawRectangleLines(static_cast<int32_t>(x1), static_cast<int32_t>(y1), static_cast<int32_t>(x2 - x1), static_cast<int32_t>(y2 - y1),
                                   GetColor(color));
            }
        } else {
            DrawLine(static_cast<int32_t>(x1), static_cast<int32_t>(y1), static_cast<int32_t>(x2), static_cast<int32_t>(y2), GetColor(color));
        }
        EndTextureMode();
    }

} // namespace QBC
