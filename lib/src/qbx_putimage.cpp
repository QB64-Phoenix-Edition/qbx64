#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <cstring>

namespace QBX {

    void Graphics::PutImage(int64_t sourceHandle, int64_t destHandle) {
        Image &dst = GraphicsInternal::GetImage(destHandle);
        Image &src = GraphicsInternal::GetImage(sourceHandle);
        if (dst.data == nullptr || src.data == nullptr) {
            return;
        }
        if (dst.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 || src.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            return;
        }
        const bool blend = GraphicsContext::Instance().GetImageState(destHandle).blendEnabled;
        if (dst.width == src.width && dst.height == src.height) {
            if (blend) {
                Rectangle srcRec = {0, 0, static_cast<float>(src.width), static_cast<float>(src.height)};
                Rectangle dstRec = {0, 0, static_cast<float>(dst.width), static_cast<float>(dst.height)};
                ImageDraw(&dst, src, srcRec, dstRec, WHITE);
            } else {
                std::size_t size = static_cast<std::size_t>(src.width) * src.height * 4;
                std::memcpy(dst.data, src.data, size);
            }
            return;
        }
        if (blend) {
            Rectangle srcRec = {0, 0, static_cast<float>(src.width), static_cast<float>(src.height)};
            Rectangle dstRec = {0, 0, static_cast<float>(dst.width), static_cast<float>(dst.height)};
            ImageDraw(&dst, src, srcRec, dstRec, WHITE);
            return;
        }
        const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
        uint8_t *dstPixels = static_cast<uint8_t *>(dst.data);
        for (int32_t y = 0; y < dst.height; ++y) {
            const int32_t sy = y * src.height / dst.height;
            for (int32_t x = 0; x < dst.width; ++x) {
                const int32_t sx = x * src.width / dst.width;
                const uint8_t *sp = srcPixels + (static_cast<std::size_t>(sy) * src.width + sx) * 4;
                uint8_t *dp = dstPixels + (static_cast<std::size_t>(y) * dst.width + x) * 4;
                std::memcpy(dp, sp, 4);
            }
        }
    }

} // namespace QBX
