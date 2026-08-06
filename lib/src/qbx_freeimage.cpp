#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::FreeImage(int32_t handle) {
        if (handle <= 0 || handle >= static_cast<int32_t>(GraphicsInternal::g_images.size())) {
            return;
        }

        // GPU textures must be unloaded on the main thread.
        if (handle < static_cast<int32_t>(GraphicsInternal::g_textures.size()) && GraphicsInternal::g_textures[handle].id != 0) {
            MainLoop::RunOnMainThread([tex = GraphicsInternal::g_textures[handle]]() { UnloadTexture(tex); });
        }

        UnloadImage(GraphicsInternal::g_images[handle]);
        GraphicsInternal::g_images[handle] = Image{};
        GraphicsInternal::g_imageModes[handle] = 0;
        if (handle < static_cast<int32_t>(GraphicsInternal::g_textures.size())) {
            GraphicsInternal::g_textures[handle] = Texture2D{};
        }
    }

} // namespace QBC
