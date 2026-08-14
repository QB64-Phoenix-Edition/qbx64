#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include <cstdint>

namespace QBX {

    int64_t Graphics::NewImage(int64_t w, int64_t h, int32_t bpp) {
        return GraphicsContext::Instance().NewImage(w, h, bpp);
    }

} // namespace QBX
