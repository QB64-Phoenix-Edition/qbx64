#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    uint32_t Graphics::BackgroundColor(int64_t handle) {
        return GraphicsContext::Instance().BackgroundColor(handle);
    }

    uint32_t Graphics::ForegroundColor(int64_t handle) {
        return GraphicsContext::Instance().ForegroundColor(handle);
    }

} // namespace QBX
