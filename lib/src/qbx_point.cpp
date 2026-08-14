#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <cstring>

namespace QBX {

    int64_t Graphics::Point(int64_t x, int64_t y) {
        Image &img = GraphicsInternal::GetImage(GetSource());
        if (img.data == nullptr || x < 0 || y < 0 || x >= img.width || y >= img.height) {
            return 0;
        }
        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            return static_cast<int64_t>(static_cast<const uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)]);
        }
        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            return 0;
        }
        const uint8_t *p = static_cast<const uint8_t *>(img.data) + (static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)) * 4;
        uint32_t value = 0;
        std::memcpy(&value, p, sizeof(value));
        return static_cast<int64_t>(value);
    }

} // namespace QBX
