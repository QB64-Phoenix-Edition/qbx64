#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBC {

    void Graphics::Cls(uint32_t color, int32_t method) {
        GraphicsContext::Instance().Cls(color, method);
    }

} // namespace QBC
