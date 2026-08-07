#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>

namespace QBC {

    int64_t Graphics::GetWidth(int64_t handle) {
        const std::size_t index = GraphicsInternal::ImageHandleToIndex(handle);
        if (index >= GraphicsInternal::g_images.size() || GraphicsInternal::g_images[index].data == nullptr) {
            return 0;
        }
        if (GraphicsInternal::g_imageModes[index] == 0) {
            return m_textCols;
        }
        return static_cast<int64_t>(GraphicsInternal::g_images[index].width);
    }

    int64_t Graphics::GetHeight(int64_t handle) {
        const std::size_t index = GraphicsInternal::ImageHandleToIndex(handle);
        if (index >= GraphicsInternal::g_images.size() || GraphicsInternal::g_images[index].data == nullptr) {
            return 0;
        }
        if (GraphicsInternal::g_imageModes[index] == 0) {
            return m_textRows;
        }
        return static_cast<int64_t>(GraphicsInternal::g_images[index].height);
    }

    int64_t Graphics::GetPixelSize(int64_t handle) {
        const std::size_t index = GraphicsInternal::ImageHandleToIndex(handle);
        if (index >= GraphicsInternal::g_images.size() || GraphicsInternal::g_images[index].data == nullptr) {
            return 0;
        }
        const Image &img = GraphicsInternal::g_images[index];
        if (img.width <= 0 || img.height <= 0) {
            return 0;
        }
        const int64_t bytes =
            static_cast<int64_t>(GetPixelDataSize(img.width, img.height, img.format)) / (static_cast<int64_t>(img.width) * static_cast<int64_t>(img.height));
        return bytes > 0 ? bytes : 0;
    }

} // namespace QBC
