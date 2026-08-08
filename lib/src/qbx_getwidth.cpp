#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"

namespace QBC {

    int64_t Graphics::GetWidth(int64_t handle) {
        if (handle == -1) {
            handle = m_destHandle;
        }
        return GraphicsContext::Instance().GetWidth(handle);
    }

    int64_t Graphics::GetHeight(int64_t handle) {
        if (handle == -1) {
            handle = m_destHandle;
        }
        return GraphicsContext::Instance().GetHeight(handle);
    }

    int64_t Graphics::GetPixelSize(int64_t handle) {
        if (handle == -1) {
            handle = m_destHandle;
        }
        return GraphicsContext::Instance().GetPixelSize(handle);
    }

} // namespace QBC
