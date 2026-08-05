#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Present() {
        if (!m_active)
            return;
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(
            GraphicsInternal::g_screenTarget.texture,
            {0, 0, static_cast<float>(GraphicsInternal::g_screenTarget.texture.width), static_cast<float>(-GraphicsInternal::g_screenTarget.texture.height)},
            {0, 0}, WHITE);
        EndDrawing();
    }

} // namespace QBC
