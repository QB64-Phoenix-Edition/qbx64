#include "qbx_graphics.hpp"

namespace QBC {

    void Graphics::Source(int32_t handle) {
        m_sourceHandle = handle;
    }

    int32_t Graphics::GetSource() {
        return m_sourceHandle;
    }

} // namespace QBC
