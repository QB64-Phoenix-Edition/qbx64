#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>
#include <cstring>
#include <utility>

namespace QBC {

    int32_t Graphics::LoadImage(const char *filename, int32_t mode) {
        (void)mode;
        SetTraceLogLevel(LOG_WARNING);
        if (GraphicsInternal::g_images.empty()) {
            GraphicsInternal::g_images.push_back(GenImageColor(640, 480, BLACK));
        }

        Image img = ::LoadImage(filename);
        if (img.data == nullptr) {
            return 0;
        }

        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }

        // Raylib stores images as R,G,B,A.  QB64 expects memory to read as
        // 0xAARRGGBB on little-endian, which is B,G,R,A in bytes.  Swap R and B.
        if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            uint8_t *p = static_cast<uint8_t *>(img.data);
            for (int i = 0; i < img.width * img.height; ++i) {
                std::swap(p[0], p[2]);
                p += 4;
            }
        }

        GraphicsInternal::g_images.push_back(img);
        return static_cast<int32_t>(GraphicsInternal::g_images.size() - 1);
    }

} // namespace QBC
