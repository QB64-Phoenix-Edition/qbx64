#include "qbx_graphics.hpp"

namespace QBC {

    uint32_t Graphics::RGB32(int32_t r, int32_t g, int32_t b, int32_t a) {
        return (static_cast<uint32_t>(a & 0xFF) << 24) | (static_cast<uint32_t>(r & 0xFF) << 16) | (static_cast<uint32_t>(g & 0xFF) << 8) |
               static_cast<uint32_t>(b & 0xFF);
    }

} // namespace QBC
