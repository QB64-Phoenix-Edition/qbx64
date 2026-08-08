#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    void Graphics::FreeImage(int64_t handle) {
        GraphicsContext::Instance().FreeImage(handle);
    }

} // namespace QBX
