#include "qbx_graphics.hpp"

namespace QBC {

    int32_t Graphics::GetWidth(int32_t handle) {
        (void)handle;
        return 640;
    }

    int32_t Graphics::GetHeight(int32_t handle) {
        (void)handle;
        return 480;
    }

    int32_t Graphics::GetPixelSize(int32_t handle) {
        (void)handle;
        return 4;
    }

} // namespace QBC
