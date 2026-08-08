#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>

namespace QBC {

    int64_t Graphics::NewImage(int64_t w, int64_t h, int32_t bpp) {
        SetTraceLogLevel(LOG_WARNING);
        TraceLog(LOG_INFO, "Runtime: Graphics::NewImage(%d, %d, %d)", static_cast<int>(w), static_cast<int>(h), bpp);
        GraphicsContext &gc = GraphicsContext::Instance();
        const int64_t handle = gc.NewImage(w, h, bpp);
        if (m_destHandle == 0) {
            m_destHandle = gc.GetDest();
        }
        if (m_sourceHandle == 0) {
            m_sourceHandle = gc.GetSource();
        }
        return handle;
    }

} // namespace QBC
