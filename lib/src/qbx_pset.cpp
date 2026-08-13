#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

namespace QBX {

    void Graphics::PSet(float x, float y, std::optional<uint32_t> color, bool isPreset) {
        SetCursor(x, y);
        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }
        const uint32_t c = color.has_value() ? color.value() : (isPreset ? BackgroundColor() : ForegroundColor());
        const bool blend = GraphicsContext::Instance().GetImageState(destHandle).blendEnabled;
        DrawPixel(img, static_cast<int32_t>(x), static_cast<int32_t>(y), GetQbcColor(c), blend);
    }

} // namespace QBX
