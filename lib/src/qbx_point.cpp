#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>
#include <cstring>

namespace QBC {

    int32_t Graphics::Point(int32_t x, int32_t y) {
        Image &img = GraphicsInternal::GetImage(m_sourceHandle);
        if (img.data == nullptr || img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 || x < 0 || y < 0 || x >= img.width || y >= img.height) {
            return 0;
        }
        const uint8_t *p = static_cast<const uint8_t *>(img.data) + (static_cast<std::size_t>(y) * img.width + x) * 4;
        uint32_t value = 0;
        std::memcpy(&value, p, sizeof(value));
        return static_cast<int32_t>(value);
    }

} // namespace QBC
