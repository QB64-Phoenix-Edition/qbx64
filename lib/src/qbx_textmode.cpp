#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_string.hpp"

#include "../external/raylib/include/raylib.h"

#include <algorithm>
#include <cstring>

#include "fonts/vga8x16.hh"
#include "fonts/vga8x8.hh"

namespace QBX {

    namespace {

        // Legacy font atlas helpers retained for compatibility.  The runtime
        // rendering path now uses the fonts loaded by GraphicsContext, but these
        // remain available to any code still linking against
        // GraphicsInternal::{Load,Unload}BuiltinFonts/GetFont.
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
            std::free(bf.font.glyphs);
            std::free(bf.font.recs);
            bf.font.glyphs = nullptr;
            bf.font.recs = nullptr;
            bf.font.glyphCount = 0;
            bf.loaded = false;
        }

    } // namespace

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

        Screen(mode, 0, 0, 1);
    }

    void Graphics::Width(int64_t cols, int64_t rows) {
        if (cols < 1 || rows < 1) {
            return;
        }
        GraphicsContext::Instance().Width(cols, rows);
    }

    void Graphics::Locate(int64_t row, int64_t col, int32_t visible) {
        GraphicsContext::Instance().Locate(row, col, visible);
    }

    void Graphics::SetColor(int32_t fg, int32_t bg, int32_t border) {
        (void)border;
        GraphicsContext::Instance().SetColor(fg, bg, border);
    }

    void Graphics::Font(int64_t fontHeight) {
        if (!GraphicsContext::Instance().IsActive()) {
            return;
        }
        GraphicsContext::Instance().Font(fontHeight);
    }

    void Graphics::PrintString(const char *text, bool newline) {
        if (!text) {
            return;
        }
        GraphicsContext::Instance().PrintString(text, newline);
    }

    void Graphics::PrintStringAt(int64_t col, int64_t row, const char *text) {
        if (!text) {
            return;
        }
        GraphicsContext::Instance().PrintStringAt(col, row, text);
    }

    int64_t Graphics::CursorCol() {
        return GraphicsContext::Instance().CursorCol();
    }

    int64_t Graphics::CursorRow() {
        return GraphicsContext::Instance().CursorRow();
    }

    int64_t Graphics::FontWidth() {
        return GraphicsContext::Instance().FontWidth();
    }

    int64_t Graphics::FontHeight() {
        return GraphicsContext::Instance().FontHeight();
    }

    bool Graphics::IsTextMode(int64_t handle) {
        if (handle == -1) {
            handle = GraphicsContext::Instance().GetDest();
        }
        return GraphicsContext::Instance().IsTextMode(handle);
    }

    void Graphics::ShowWindow() {
        if (!GraphicsContext::Instance().IsActive()) {
            SetInitiallyHidden(false);
            SetSuppressAutoCreate(false);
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
        if (!GraphicsContext::Instance().IsActive()) {
            SetInitiallyHidden(true);
            return;
        }
        if (MainLoop::IsMainThread()) {
            SetWindowState(FLAG_WINDOW_HIDDEN);
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::HideWindow(); });
        }
    }

    void Graphics::SetResizable(bool enabled) {
        GraphicsContext::Instance().SetResizable(enabled);
        if (!GraphicsContext::Instance().IsActive()) {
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

} // namespace QBX
