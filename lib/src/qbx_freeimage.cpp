#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::FreeImage(int64_t handle) {
        const std::size_t index = GraphicsInternal::ImageHandleToIndex(handle);
        if (index == 0 || index >= GraphicsInternal::g_images.size() || GraphicsInternal::g_images[index].data == nullptr) {
            return;
        }

        // GPU textures must be unloaded on the main thread.
        if (index < GraphicsInternal::g_textures.size() && GraphicsInternal::g_textures[index].id != 0) {
            MainLoop::RunOnMainThread([tex = GraphicsInternal::g_textures[index]]() { UnloadTexture(tex); });
        }

        UnloadImage(GraphicsInternal::g_images[index]);
        GraphicsInternal::ReleaseImageSlot(index);
    }

} // namespace QBC
