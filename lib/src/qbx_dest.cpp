#include "qbx_graphics.hpp"

namespace QBC {

    void Graphics::Dest(int64_t handle) {
        m_destHandle = handle;
        m_destHandleSet = true;
    }

    int64_t Graphics::GetDest() {
        return m_destHandle;
    }

} // namespace QBC
