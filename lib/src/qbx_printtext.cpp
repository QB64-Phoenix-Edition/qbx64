#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

#include <string>

namespace QBC {

    void Graphics::PrintText(const char *text, int32_t x, int32_t y, uint32_t color) {
        if (!m_active.load() || !text)
            return;

        if (MainLoop::IsMainThread()) {
            BeginTextureMode(GraphicsInternal::g_screenTarget);
            DrawText(text, x, y, 16, GetQbcColor(color));
            EndTextureMode();
        } else {
            std::string textCopy(text);
            MainLoop::RunOnMainThread([textCopy, x, y, color]() { Graphics::PrintText(textCopy.c_str(), x, y, color); });
        }
    }

} // namespace QBC
