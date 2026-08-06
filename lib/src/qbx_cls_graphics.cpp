#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Cls(uint32_t color, int32_t method) {
        (void)color;
        (void)method;

        if (IsTextMode()) {
            std::lock_guard<std::mutex> lock(m_textMutex);
            m_textBuffer.assign(static_cast<std::size_t>(m_textCols * m_textRows), TextCell{' ', m_textFg, m_textBg});
            m_cursorCol = 1;
            m_cursorRow = 1;
            m_textDirty = true;
            return;
        }

        Image &img = GraphicsInternal::GetImage(m_destHandle);
        if (img.data == nullptr) {
            return;
        }
        ImageClearBackground(&img, GetQbcColor(color));
    }

} // namespace QBC
