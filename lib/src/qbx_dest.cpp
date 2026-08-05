#include "qbx_graphics.hpp"

namespace QBC {

    void Graphics::Dest(int32_t handle) {
        m_destHandle = handle;
    }

    int32_t Graphics::GetDest() {
        return m_destHandle;
    }

} // namespace QBC
