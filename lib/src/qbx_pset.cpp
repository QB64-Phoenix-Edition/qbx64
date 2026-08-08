#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

namespace QBX {

    void Graphics::PSet(float x, float y, uint32_t color, int32_t flags) {
        (void)flags;
        SetCursor(x, y);
        Image &img = GraphicsInternal::GetImage(GetDest());
        if (img.data == nullptr) {
            return;
        }
        ImageDrawPixel(&img, static_cast<int32_t>(x), static_cast<int32_t>(y), GetQbcColor(color));
    }

} // namespace QBX
