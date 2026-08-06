#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Present() {
        if (!m_active.load())
            return;

        if (MainLoop::IsMainThread()) {
            Image &img = GraphicsInternal::GetImage(m_destHandle);
            Texture2D &tex = GraphicsInternal::GetTexture(m_destHandle);
            if (tex.id != 0 && img.data != nullptr) {
                UpdateTexture(tex, img.data);
            }

            BeginDrawing();
            ClearBackground(BLACK);
            if (tex.id != 0) {
                DrawTextureRec(tex, {0, 0, static_cast<float>(tex.width), static_cast<float>(-tex.height)}, {0, 0}, WHITE);
            }
            EndDrawing();
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::Present(); });
        }
    }

} // namespace QBC
