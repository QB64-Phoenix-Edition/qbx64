#include "qbx_graphics.hpp"

namespace QBC {

    void Graphics::Source(int64_t handle) {
        m_sourceHandle = handle;
        m_sourceHandleSet = true;
    }

    int64_t Graphics::GetSource() {
        return m_sourceHandle;
    }

} // namespace QBC
