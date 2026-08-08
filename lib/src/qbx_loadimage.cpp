#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>
#include <cstring>

namespace QBX {

    int64_t Graphics::LoadImage(const char *filename, int32_t mode) {
        (void)mode;
        SetTraceLogLevel(LOG_WARNING);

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

        const int64_t imageMode = (mode == 0) ? 32 : static_cast<int64_t>(mode);
        return GraphicsContext::Instance().NewImageFromRaylib(img, imageMode);
    }

} // namespace QBX
