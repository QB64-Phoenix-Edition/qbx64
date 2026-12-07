// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

namespace QBX {

    static bool ClipPointToView(int32_t x, int32_t y, const GraphicsContext::ImageState &state) {
        if (!state.hasView) {
            return true;
        }
        return x >= state.viewMinX && x <= state.viewMaxX && y >= state.viewMinY && y <= state.viewMaxY;
    }

    void Graphics::PSet(float x, float y, std::optional<uint32_t> color, bool isPreset) {
        SetCursor(x, y);
        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);
        const float dx = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, x, 0) : x;
        const float dy = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, y, 1) : y;
        float ax = dx;
        float ay = dy;
        if (state.hasView && !state.viewScreen) {
            ax += static_cast<float>(state.viewMinX);
            ay += static_cast<float>(state.viewMinY);
        }
        const int32_t ix = static_cast<int32_t>(std::lround(ax));
        const int32_t iy = static_cast<int32_t>(std::lround(ay));
        if (!ClipPointToView(ix, iy, state)) {
            return;
        }
        const uint32_t c = color.has_value() ? color.value() : (isPreset ? BackgroundColor() : ForegroundColor());
        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            const uint8_t index = ResolveColorIndex(c, state.palette);
            DrawPixel(img, ix, iy, index);
        } else {
            const bool blend = state.blendEnabled;
            DrawPixel(img, ix, iy, GetQbcColor(c), blend);
        }
    }

} // namespace QBX
