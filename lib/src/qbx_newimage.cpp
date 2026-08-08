#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

#include <cstdint>

namespace QBX {

    int64_t Graphics::NewImage(int64_t w, int64_t h, int32_t bpp) {
        SetTraceLogLevel(LOG_WARNING);
        TraceLog(LOG_INFO, "Runtime: Graphics::NewImage(%d, %d, %d)", static_cast<int>(w), static_cast<int>(h), bpp);
        return GraphicsContext::Instance().NewImage(w, h, bpp);
    }

} // namespace QBX
