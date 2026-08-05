#include "qbx_graphics.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    uint32_t Graphics::RGB32(int32_t r, int32_t g, int32_t b, int32_t a) {
        Color c = {static_cast<unsigned char>(r), static_cast<unsigned char>(g), static_cast<unsigned char>(b), static_cast<unsigned char>(a)};
        return static_cast<uint32_t>(ColorToInt(c));
    }

} // namespace QBC
