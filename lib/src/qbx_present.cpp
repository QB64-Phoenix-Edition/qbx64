#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    void Graphics::Present() {
        if (!m_active.load()) {
            return;
        }

        if (MainLoop::IsMainThread()) {
            if (IsTextMode(m_destHandle)) {
                std::lock_guard<std::mutex> lock(m_textMutex);

                const Color bg = GetTextColor(m_textBg);
                const auto &font = GraphicsInternal::GetFont(m_fontHeight);
                const int32_t cellW = m_fontWidth;
                const int32_t cellH = m_fontHeight;

                BeginDrawing();
                ClearBackground(bg);

                for (int32_t row = 0; row < m_textRows; ++row) {
                    for (int32_t col = 0; col < m_textCols; ++col) {
                        const TextCell &cell = m_textBuffer[static_cast<std::size_t>(row * m_textCols + col)];
                        const int32_t x = col * cellW;
                        const int32_t y = row * cellH;

                        if (cell.bg != m_textBg) {
                            DrawRectangle(x, y, cellW, cellH, GetTextColor(cell.bg));
                        }

                        if (cell.ch != ' ' && cell.ch != 0) {
                            DrawTextCodepoint(font, static_cast<int32_t>(cell.ch), Vector2{static_cast<float>(x), static_cast<float>(y)},
                                              static_cast<float>(m_fontHeight), GetTextColor(cell.fg));
                        }
                    }
                }

                EndDrawing();
            } else {
                Image &img = GraphicsInternal::GetImage(m_destHandle);
                Texture2D &tex = GraphicsInternal::GetTexture(m_destHandle);
                if (tex.id != 0 && img.data != nullptr) {
                    UpdateTexture(tex, img.data);
                }

                BeginDrawing();
                ClearBackground(BLACK);
                if (tex.id != 0) {
                    DrawTextureRec(tex, {0, 0, static_cast<float>(tex.width), static_cast<float>(-tex.height)}, {0, 0}, WHITE);
                }
                EndDrawing();
            }
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::Present(); });
        }
    }

} // namespace QBC
