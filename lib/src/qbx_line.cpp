#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

namespace QBX {

    void Graphics::Line(float x1, float y1, float x2, float y2, std::optional<uint32_t> color, int32_t style, uint32_t pattern, int32_t flags) {
        (void)style;
        (void)pattern;
        SetCursor(x2, y2);
        Image &img = GraphicsInternal::GetImage(GetDest());
        if (img.data == nullptr) {
            return;
        }
        Color c = GetQbcColor(color.has_value() ? color.value() : ForegroundColor());
        int32_t ix1 = static_cast<int32_t>(x1);
        int32_t iy1 = static_cast<int32_t>(y1);
        int32_t ix2 = static_cast<int32_t>(x2);
        int32_t iy2 = static_cast<int32_t>(y2);
        if (flags & 2) { // BF
            int32_t w = ix2 - ix1 + 1;
            int32_t h = iy2 - iy1 + 1;
            ImageDrawRectangle(&img, ix1, iy1, w, h, c);
        } else if (flags & 1) { // B
            int32_t w = ix2 - ix1 + 1;
            int32_t h = iy2 - iy1 + 1;
            ImageDrawRectangleLines(&img, {static_cast<float>(ix1), static_cast<float>(iy1), static_cast<float>(w), static_cast<float>(h)}, 1, c);
        } else {
            ImageDrawLine(&img, ix1, iy1, ix2, iy2, c);
        }
    }

} // namespace QBX
