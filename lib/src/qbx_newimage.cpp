#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    int32_t Graphics::NewImage(int32_t w, int32_t h, int32_t bpp) {
        (void)w;
        (void)h;
        (void)bpp;
        TraceLog(LOG_INFO, "Runtime: func__newimage(%d, %d, %d)", w, h, bpp);
        return 1;
    }

} // namespace QBC
