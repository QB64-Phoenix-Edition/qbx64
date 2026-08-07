#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_string.hpp"

#include "../raylib/include/raylib.h"

#include <algorithm>
#include <cstring>

#include "fonts/vga8x16.hh"
#include "fonts/vga8x8.hh"

namespace QBC {

    namespace {

        struct BuiltinFont {
            Font font{};
            int32_t charHeight = 0;
            bool loaded = false;
        };

        BuiltinFont g_font8;
        BuiltinFont g_font16;

        Font CreateFontFromData(int32_t charHeight, const unsigned char *data) {
            Font font{};
            constexpr int32_t gridCols = 16;
            constexpr int32_t gridRows = 16;
            constexpr int32_t charWidth = 8;
            const int32_t atlasW = gridCols * charWidth;
            const int32_t atlasH = gridRows * charHeight;

            Image atlas = GenImageColor(atlasW, atlasH, BLANK);
            for (int32_t ch = 0; ch < 256; ++ch) {
                const int32_t gridCol = ch % gridCols;
                const int32_t gridRow = ch / gridCols;
                for (int32_t row = 0; row < charHeight; ++row) {
                    const uint8_t bits = static_cast<uint8_t>(data[ch * charHeight + row]);
                    for (int32_t bit = 0; bit < charWidth; ++bit) {
                        if ((bits & (0x80 >> bit)) != 0) {
                            const int32_t x = gridCol * charWidth + bit;
                            const int32_t y = gridRow * charHeight + row;
                            ImageDrawPixel(&atlas, x, y, WHITE);
                        }
                    }
                }
            }

            font.baseSize = charHeight;
            font.glyphCount = 256;
            font.glyphPadding = 0;
            font.texture = LoadTextureFromImage(atlas);
            UnloadImage(atlas);

            font.glyphs = static_cast<GlyphInfo *>(std::malloc(sizeof(GlyphInfo) * 256));
            font.recs = static_cast<Rectangle *>(std::malloc(sizeof(Rectangle) * 256));
            std::memset(font.glyphs, 0, sizeof(GlyphInfo) * 256);

            for (int32_t ch = 0; ch < 256; ++ch) {
                const int32_t gridCol = ch % gridCols;
                const int32_t gridRow = ch / gridCols;
                font.glyphs[ch].value = ch;
                font.glyphs[ch].offsetX = 0;
                font.glyphs[ch].offsetY = 0;
                font.glyphs[ch].advanceX = charWidth;
                font.recs[ch].x = static_cast<float>(gridCol * charWidth);
                font.recs[ch].y = static_cast<float>(gridRow * charHeight);
                font.recs[ch].width = static_cast<float>(charWidth);
                font.recs[ch].height = static_cast<float>(charHeight);
            }

            return font;
        }

        void UnloadBuiltinFont(BuiltinFont &bf) {
            if (!bf.loaded) {
                return;
            }
            if (bf.font.texture.id != 0) {
                UnloadTexture(bf.font.texture);
            }
            if (bf.font.glyphs != nullptr) {
                std::free(bf.font.glyphs);
                bf.font.glyphs = nullptr;
            }
            if (bf.font.recs != nullptr) {
                std::free(bf.font.recs);
                bf.font.recs = nullptr;
            }
            bf.font.glyphCount = 0;
            bf.loaded = false;
        }

        Color MakeTextColor(uint32_t attr) {
            static constexpr uint32_t palette[16] = {
                0x000000, 0x0000AA, 0x00AA00, 0x00AAAA, 0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
                0x555555, 0x5555FF, 0x55FF55, 0x55FFFF, 0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF,
            };
            const uint32_t argb = (attr < 16) ? palette[attr & 0xF] : attr;
            return Color{
                static_cast<unsigned char>((argb >> 16) & 0xFF),
                static_cast<unsigned char>((argb >> 8) & 0xFF),
                static_cast<unsigned char>(argb & 0xFF),
                255,
            };
        }

    } // namespace

    Color GetTextColor(uint32_t attr) {
        return MakeTextColor(attr);
    }

    namespace GraphicsInternal {

        void LoadBuiltinFonts() {
            if (!g_font8.loaded) {
                g_font8.font = CreateFontFromData(8, vga8x8);
                g_font8.charHeight = 8;
                g_font8.loaded = true;
            }
            if (!g_font16.loaded) {
                g_font16.font = CreateFontFromData(16, vga8x16);
                g_font16.charHeight = 16;
                g_font16.loaded = true;
            }
        }

        void UnloadBuiltinFonts() {
            UnloadBuiltinFont(g_font8);
            UnloadBuiltinFont(g_font16);
        }

        const Font &GetFont(int64_t fontHeight) {
            if (fontHeight <= 8) {
                return g_font8.font;
            }
            return g_font16.font;
        }

    } // namespace GraphicsInternal

    void Graphics::Screen(int32_t mode) {
        if (Console::IsConsoleOnly()) {
            if (mode == 0) {
                return;
            }
            Error::Raise();
            return;
        }

        if (!m_active.load()) {
            Init();
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([mode]() { Graphics::Screen(mode); });
            return;
        }

        if (mode == 0) {
            m_destHandle = 0;
            m_sourceHandle = 0;
            m_fontWidth = 8;
            m_fontHeight = 16;
            m_textCols = 80;
            m_textRows = 25;
            m_textFg = 7;
            m_textBg = 0;
            m_cursorCol = 1;
            m_cursorRow = 1;
            m_cursorVisible = false;

            GraphicsInternal::SetMode(0, 0);
            SetWindowSize(static_cast<int>(m_textCols * m_fontWidth), static_cast<int>(m_textRows * m_fontHeight));

            {
                std::lock_guard<std::mutex> lock(m_textMutex);
                m_textBuffer.assign(static_cast<std::size_t>(m_textCols * m_textRows), TextCell{' ', m_textFg, m_textBg});
                m_textDirty = true;
            }
        } else {
            GraphicsInternal::SetMode(0, mode);
        }
    }

    void Graphics::Width(int64_t cols, int64_t rows) {
        if (!m_active.load() || cols < 1 || rows < 1) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([cols, rows]() { Graphics::Width(cols, rows); });
            return;
        }

        m_textCols = cols;
        m_textRows = rows;
        SetWindowSize(static_cast<int>(m_textCols * m_fontWidth), static_cast<int>(m_textRows * m_fontHeight));

        if (m_cursorCol > m_textCols) {
            m_cursorCol = m_textCols;
        }
        if (m_cursorRow > m_textRows) {
            m_cursorRow = m_textRows;
        }
        if (m_cursorCol < 1) {
            m_cursorCol = 1;
        }
        if (m_cursorRow < 1) {
            m_cursorRow = 1;
        }

        {
            std::lock_guard<std::mutex> lock(m_textMutex);
            m_textBuffer.assign(static_cast<std::size_t>(m_textCols * m_textRows), TextCell{' ', m_textFg, m_textBg});
            m_textDirty = true;
        }
    }

    void Graphics::Locate(int64_t row, int64_t col, int32_t visible) {
        if (row > 0) {
            m_cursorRow = row;
            if (m_cursorRow > m_textRows) {
                m_cursorRow = m_textRows;
            }
            if (m_cursorRow < 1) {
                m_cursorRow = 1;
            }
        }
        if (col > 0) {
            m_cursorCol = col;
            if (m_cursorCol > m_textCols) {
                m_cursorCol = m_textCols;
            }
            if (m_cursorCol < 1) {
                m_cursorCol = 1;
            }
        }
        if (visible == 0) {
            m_cursorVisible = false;
        } else if (visible > 0) {
            m_cursorVisible = true;
        }
    }

    void Graphics::SetColor(int32_t fg, int32_t bg, int32_t border) {
        (void)border;
        std::lock_guard<std::mutex> lock(m_textMutex);
        if (fg >= 0 && fg <= 255) {
            m_textFg = static_cast<uint8_t>(fg & 0xF);
        }
        if (bg >= 0 && bg <= 255) {
            m_textBg = static_cast<uint8_t>(bg & 0xF);
        }
    }

    void Graphics::Font(int64_t fontHeight) {
        if (!m_active.load()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([fontHeight]() { Graphics::Font(fontHeight); });
            return;
        }

        const int32_t newHeight = (fontHeight <= 8) ? 8 : 16;
        if (newHeight == m_fontHeight) {
            return;
        }
        m_fontHeight = newHeight;
        m_fontWidth = 8;
        SetWindowSize(static_cast<int>(m_textCols * m_fontWidth), static_cast<int>(m_textRows * m_fontHeight));
    }

    namespace {

        void ScrollTextBuffer(std::vector<Graphics::TextCell> &buffer, int64_t cols, int64_t rows, uint8_t fg, uint8_t bg) {
            for (int32_t row = 1; row < rows; ++row) {
                std::copy(buffer.begin() + row * cols, buffer.begin() + (row + 1) * cols, buffer.begin() + (row - 1) * cols);
            }
            std::fill(buffer.begin() + (rows - 1) * cols, buffer.end(), Graphics::TextCell{' ', fg, bg});
        }

    } // namespace

    void Graphics::PrintString(const char *text, bool newline) {
        if (!text) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (ch == '\n') {
                m_cursorCol = 1;
                m_cursorRow++;
                if (m_cursorRow > m_textRows) {
                    ScrollTextBuffer(m_textBuffer, m_textCols, m_textRows, m_textFg, m_textBg);
                    m_cursorRow = m_textRows;
                }
            } else if (ch == '\r') {
                continue;
            } else {
                if (m_cursorRow > m_textRows) {
                    ScrollTextBuffer(m_textBuffer, m_textCols, m_textRows, m_textFg, m_textBg);
                    m_cursorRow = m_textRows;
                }
                if (m_cursorCol > m_textCols) {
                    m_cursorCol = 1;
                    m_cursorRow++;
                    if (m_cursorRow > m_textRows) {
                        ScrollTextBuffer(m_textBuffer, m_textCols, m_textRows, m_textFg, m_textBg);
                        m_cursorRow = m_textRows;
                    }
                }

                const int64_t index = (m_cursorRow - 1) * m_textCols + (m_cursorCol - 1);
                m_textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, m_textFg, m_textBg};
                m_cursorCol++;
            }
        }

        if (newline) {
            m_cursorCol = 1;
            m_cursorRow++;
            if (m_cursorRow > m_textRows) {
                ScrollTextBuffer(m_textBuffer, m_textCols, m_textRows, m_textFg, m_textBg);
                m_cursorRow = m_textRows;
            }
        }

        m_textDirty = true;
    }

    void Graphics::PrintStringAt(int64_t col, int64_t row, const char *text) {
        if (!text) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        int64_t currentRow = row;
        int64_t currentCol = col;

        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (ch == '\n') {
                currentRow++;
                currentCol = col;
                continue;
            }
            if (ch == '\r') {
                continue;
            }
            if (currentRow < 1 || currentRow > m_textRows || currentCol < 1 || currentCol > m_textCols) {
                currentCol++;
                continue;
            }

            const int64_t index = (currentRow - 1) * m_textCols + (currentCol - 1);
            m_textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, m_textFg, m_textBg};
            currentCol++;
        }

        m_textDirty = true;
    }

    int64_t Graphics::CursorCol() {
        return m_cursorCol;
    }

    int64_t Graphics::CursorRow() {
        return m_cursorRow;
    }

    int64_t Graphics::FontWidth() {
        return m_fontWidth;
    }

    int64_t Graphics::FontHeight() {
        return m_fontHeight;
    }

    bool Graphics::IsTextMode(int64_t handle) {
        if (handle == -1) {
            handle = m_destHandle;
        }
        return GraphicsInternal::GetMode(handle) == 0;
    }

    void Graphics::ShowWindow() {
        if (!m_active.load()) {
            m_initiallyHidden = false;
            m_suppressAutoCreate.store(false);
            Init();
            return;
        }
        if (MainLoop::IsMainThread()) {
            ClearWindowState(FLAG_WINDOW_HIDDEN);
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::ShowWindow(); });
        }
    }

    void Graphics::HideWindow() {
        if (!m_active.load()) {
            m_initiallyHidden = true;
            if (m_suppressAutoCreate.load()) {
                return;
            }
            Init();
            return;
        }
        if (MainLoop::IsMainThread()) {
            SetWindowState(FLAG_WINDOW_HIDDEN);
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::HideWindow(); });
        }
    }

    void Graphics::SetResizable(bool enabled) {
        if (enabled) {
            m_resizable = true;
        } else {
            m_resizable = false;
        }
        if (!m_active.load()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            if (enabled) {
                SetWindowState(FLAG_WINDOW_RESIZABLE);
            } else {
                ClearWindowState(FLAG_WINDOW_RESIZABLE);
            }
        } else {
            MainLoop::RunOnMainThread([enabled]() { Graphics::SetResizable(enabled); });
        }
    }

} // namespace QBC
