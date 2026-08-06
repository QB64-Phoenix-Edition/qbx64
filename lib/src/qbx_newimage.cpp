#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>

namespace QBC {

    int32_t Graphics::NewImage(int32_t w, int32_t h, int32_t bpp) {
        SetTraceLogLevel(LOG_WARNING);
        TraceLog(LOG_INFO, "Runtime: Graphics::NewImage(%d, %d, %d)", w, h, bpp);

        if (GraphicsInternal::g_images.empty()) {
            GraphicsInternal::g_images.push_back(GenImageColor(640, 480, BLACK));
            GraphicsInternal::g_imageModes.push_back(32);
            GraphicsInternal::g_textures.emplace_back();
        }

        Image img = GenImageColor(w, h, BLACK);
        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }
        GraphicsInternal::g_images.push_back(img);
        int32_t mode = (bpp == 0) ? 32 : bpp;
        GraphicsInternal::g_imageModes.push_back(mode);
        GraphicsInternal::g_textures.emplace_back();
        return static_cast<int32_t>(GraphicsInternal::g_images.size() - 1);
    }

} // namespace QBC
