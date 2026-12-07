// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    int64_t Graphics::CopyImage(int64_t sourceHandle, int32_t mode) {
        return GraphicsContext::Instance().CopyImage(sourceHandle, mode);
    }

} // namespace QBX
