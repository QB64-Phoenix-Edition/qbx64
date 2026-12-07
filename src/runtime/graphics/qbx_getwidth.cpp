// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBX {

    int64_t Graphics::GetWidth(int64_t handle) {
        if (handle == -1) {
            handle = GraphicsContext::Instance().GetDest();
        }
        return GraphicsContext::Instance().GetWidth(handle);
    }

    int64_t Graphics::GetHeight(int64_t handle) {
        if (handle == -1) {
            handle = GraphicsContext::Instance().GetDest();
        }
        return GraphicsContext::Instance().GetHeight(handle);
    }

    int64_t Graphics::GetPixelSize(int64_t handle) {
        if (handle == -1) {
            handle = GraphicsContext::Instance().GetDest();
        }
        return GraphicsContext::Instance().GetPixelSize(handle);
    }

} // namespace QBX
