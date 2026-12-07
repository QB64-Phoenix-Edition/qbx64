// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    void Graphics::FreeImage(int64_t handle) {
        GraphicsContext::Instance().FreeImage(handle);
    }

} // namespace QBX
