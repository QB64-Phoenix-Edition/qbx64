#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Cls(uint32_t color, int32_t method) {
        (void)method;
        Image &img = GraphicsInternal::GetImage(m_destHandle);
        if (img.data == nullptr) {
            return;
        }
        ImageClearBackground(&img, GetQbcColor(color));
    }

} // namespace QBC
