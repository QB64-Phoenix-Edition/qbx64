#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../external/raylib/include/raylib.h"

#include <string>

namespace QBX {

    void Graphics::PrintText(const char *text, int64_t x, int64_t y, uint32_t color) {
        if (!Graphics::IsActive() || !text)
            return;

        if (MainLoop::IsMainThread()) {
            ImageDrawText(&GraphicsInternal::GetImage(GetDest()), text, static_cast<int>(x), static_cast<int>(y), 16, GetQbcColor(color));
        } else {
            std::string textCopy(text);
            MainLoop::RunOnMainThread([textCopy, x, y, color]() { Graphics::PrintText(textCopy.c_str(), x, y, color); });
        }
    }

} // namespace QBX
