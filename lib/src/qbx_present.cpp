#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_mainloop.hpp"

namespace QBC {

    void Graphics::Present() {
        GraphicsContext::Instance().Present();
    }

} // namespace QBC
