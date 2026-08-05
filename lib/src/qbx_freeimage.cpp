#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::FreeImage(int32_t handle) {
        if (handle <= 0 || handle >= static_cast<int32_t>(GraphicsInternal::g_images.size())) {
            return;
        }
        UnloadImage(GraphicsInternal::g_images[handle]);
        GraphicsInternal::g_images[handle] = Image{};
        GraphicsInternal::g_imageModes[handle] = 0;
    }

} // namespace QBC
