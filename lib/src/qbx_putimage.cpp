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
        if (dst.width == src.width && dst.height == src.height) {
            std::size_t size = static_cast<std::size_t>(src.width) * src.height * 4;
            std::memcpy(dst.data, src.data, size);
            return;
        }
        Rectangle srcRec = {0, 0, static_cast<float>(src.width), static_cast<float>(src.height)};
        Rectangle dstRec = {0, 0, static_cast<float>(dst.width), static_cast<float>(dst.height)};
        ImageDraw(&dst, src, srcRec, dstRec, WHITE);
    }

} // namespace QBX
