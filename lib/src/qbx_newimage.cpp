#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>

namespace QBC {

    int64_t Graphics::NewImage(int64_t w, int64_t h, int32_t bpp) {
        SetTraceLogLevel(LOG_WARNING);
        TraceLog(LOG_INFO, "Runtime: Graphics::NewImage(%d, %d, %d)", static_cast<int>(w), static_cast<int>(h), bpp);

        const std::size_t index = GraphicsInternal::AcquireImageSlot();
        Image img = GenImageColor(static_cast<int>(w), static_cast<int>(h), BLACK);
        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }
        GraphicsInternal::g_images[index] = img;
        const int32_t mode = (bpp == 0) ? 32 : bpp;
        GraphicsInternal::g_imageModes[index] = static_cast<int64_t>(mode);
        GraphicsInternal::g_textures[index] = Texture2D{};
        return GraphicsInternal::ImageHandleFromIndex(index);
    }

} // namespace QBC
