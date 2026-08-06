#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>

namespace QBC {

    int32_t Graphics::GetWidth(int32_t handle) {
        if (handle < 0) {
            handle = m_destHandle;
        }
        if (IsTextMode(handle)) {
            return m_textCols;
        }
        return GraphicsInternal::GetImage(handle).width;
    }

    int32_t Graphics::GetHeight(int32_t handle) {
        if (handle < 0) {
            handle = m_destHandle;
        }
        if (IsTextMode(handle)) {
            return m_textRows;
        }
        return GraphicsInternal::GetImage(handle).height;
    }

    int32_t Graphics::GetPixelSize(int32_t handle) {
        Image &img = GraphicsInternal::GetImage(handle);
        if (img.width <= 0 || img.height <= 0) {
            return 0;
        }
        int32_t bytes = GetPixelDataSize(img.width, img.height, img.format) / (img.width * img.height);
        return bytes > 0 ? bytes : 0;
    }

} // namespace QBC
