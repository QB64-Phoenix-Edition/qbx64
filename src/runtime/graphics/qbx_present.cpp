// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "system/qbx_mainloop.hpp"

namespace QBX {

    void Graphics::Present() {
        GraphicsContext::Instance().Present();
    }

} // namespace QBX
