// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include <cstdint>
#include <cstring>

namespace QBX {

    int64_t Graphics::Point(int64_t x, int64_t y) {
        const int64_t sourceHandle = GetSource();
        Image &img = GraphicsInternal::GetImage(sourceHandle);
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(sourceHandle);
        int64_t px = x;
        int64_t py = y;
        if (state.hasView && !state.viewScreen) {
            px += static_cast<int64_t>(state.viewMinX);
            py += static_cast<int64_t>(state.viewMinY);
        }
        if (state.hasView && (px < state.viewMinX || px > state.viewMaxX || py < state.viewMinY || py > state.viewMaxY)) {
            return -1;
        }
        if (img.data == nullptr || px < 0 || py < 0 || px >= img.width || py >= img.height) {
            return -1;
        }
        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            return static_cast<int64_t>(static_cast<const uint8_t *>(img.data)[static_cast<std::size_t>(py) * img.width + static_cast<std::size_t>(px)]);
        }
        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            return -1;
        }
        const uint8_t *p = static_cast<const uint8_t *>(img.data) + (static_cast<std::size_t>(py) * img.width + static_cast<std::size_t>(px)) * 4;
        uint32_t value = 0;
        std::memcpy(&value, p, sizeof(value));
        return static_cast<int64_t>(value);
    }

} // namespace QBX

namespace QBX {
    double Graphics::PointCoord(int32_t mode) {
        float cx = GetCursorX();
        float cy = GetCursorY();
        if (mode == 0)
            return static_cast<double>(cx);
        if (mode == 1)
            return static_cast<double>(cy);
        if (mode == 2)
            return static_cast<double>(PMap(cx, 2));
        if (mode == 3)
            return static_cast<double>(PMap(cy, 3));
        return 0.0;
    }
} // namespace QBX
