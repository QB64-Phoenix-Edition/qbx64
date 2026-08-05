#include "qbx_graphics.hpp"

namespace QBC {

    void Graphics::Screen(int32_t mode) {
        if (mode == 0) {
            Cleanup();
            return;
        }
        if (!IsActive()) {
            Init();
        }
    }

} // namespace QBC
