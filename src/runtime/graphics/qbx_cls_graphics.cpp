// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    void Graphics::Cls(uint32_t color, int32_t method) {
        GraphicsContext::Instance().Cls(color, method);
    }

} // namespace QBX
