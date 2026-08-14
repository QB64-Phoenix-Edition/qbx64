#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

namespace QBX {

    void Graphics::Line(float x1, float y1, float x2, float y2, std::optional<uint32_t> color, int32_t style, uint32_t pattern, int32_t flags) {
        (void)style;
        (void)pattern;
        SetCursor(x2, y2);
        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }
        const uint32_t c = color.has_value() ? color.value() : ForegroundColor();
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);
        const int32_t ix1 = static_cast<int32_t>(x1);
        const int32_t iy1 = static_cast<int32_t>(y1);
        const int32_t ix2 = static_cast<int32_t>(x2);
        const int32_t iy2 = static_cast<int32_t>(y2);
        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            const uint8_t index = ResolveColorIndex(c, state.palette);
            if (flags & 2) { // BF
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangle(img, ix1, iy1, w, h, index);
            } else if (flags & 1) { // B
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangleOutline(img, ix1, iy1, w, h, index);
            } else {
                DrawLine(img, ix1, iy1, ix2, iy2, index);
            }
        } else {
            const bool blend = state.blendEnabled;
            const Color col = GetQbcColor(c);
            if (flags & 2) { // BF
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangle(img, ix1, iy1, w, h, col, blend);
            } else if (flags & 1) { // B
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangleOutline(img, ix1, iy1, w, h, col, blend);
            } else {
                DrawLine(img, ix1, iy1, ix2, iy2, col, blend);
            }
        }
    }

} // namespace QBX
