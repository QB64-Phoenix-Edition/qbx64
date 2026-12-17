// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "graphics/qbx_renderer.hpp"
#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "system/qbx_mainloop.hpp"
#include "string/qbx_string.hpp"
#include "window/qbx_window.hpp"

#include <algorithm>
#include <cstring>
#include <memory>

#include "fonts/vga_font.h"

namespace QBX {

    namespace {

        // Legacy font atlas helpers retained for compatibility.  The runtime
        // rendering path now uses the fonts loaded by GraphicsContext, but these
        // remain available to any code still linking against
        // GraphicsInternal::{Load,Unload}BuiltinFonts/GetFont.
        struct BuiltinFont {
            RendererFont font{};
            std::unique_ptr<GlyphInfo[]> glyphStorage;
            std::unique_ptr<Rectangle[]> recStorage;
            int32_t charHeight = 0;
            bool loaded = false;
        };

        BuiltinFont g_font8;
        BuiltinFont g_font16;

        void CreateBuiltinFont(BuiltinFont &bf, int32_t charHeight, const unsigned char *data) {
            constexpr int32_t gridCols = 16;
            constexpr int32_t gridRows = 16;
            constexpr int32_t charWidth = 8;
            const int32_t atlasW = gridCols * charWidth;
            const int32_t atlasH = gridRows * charHeight;

            Image atlas = CreateImage(atlasW, atlasH, ColorTransparent);
            for (int32_t ch = 0; ch < 256; ++ch) {
                const int32_t gridCol = ch % gridCols;
                const int32_t gridRow = ch / gridCols;
                for (int32_t row = 0; row < charHeight; ++row) {
                    const uint8_t bits = static_cast<uint8_t>(data[ch * charHeight + row]);
                    for (int32_t bit = 0; bit < charWidth; ++bit) {
                        if ((bits & (0x80 >> bit)) != 0) {
                            const int32_t x = gridCol * charWidth + bit;
                            const int32_t y = gridRow * charHeight + row;
                            DrawPixel(atlas, x, y, ColorToBgra(ColorWhite), false);
                        }
                    }
                }
            }

            bf.glyphStorage = std::make_unique<GlyphInfo[]>(256);
            bf.recStorage = std::make_unique<Rectangle[]>(256);
            RendererFont &font = bf.font;
            font.baseSize = charHeight;
            font.glyphCount = 256;
            font.glyphPadding = 0;
            font.texture.id = Renderer::LoadTextureFromImage(ToRendererImage(atlas));
            font.texture.width = atlas.width;
            font.texture.height = atlas.height;
            font.texture.mipmaps = 1;
            font.texture.format = atlas.format;
            FreeImageData(atlas);

            font.glyphs = bf.glyphStorage.get();
            font.recs = bf.recStorage.get();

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
        }

        void UnloadBuiltinFont(BuiltinFont &bf) {
            if (!bf.loaded) {
                return;
            }
            if (bf.font.texture.id != 0) {
                Renderer::UnloadTexture(bf.font.texture.id);
            }
            bf.font = RendererFont{};
            bf.glyphStorage.reset();
            bf.recStorage.reset();
            bf.loaded = false;
        }

    } // namespace

    namespace GraphicsInternal {

        void LoadBuiltinFonts() {
            if (!g_font8.loaded) {
                CreateBuiltinFont(g_font8, 8, vga8x8);
                g_font8.charHeight = 8;
                g_font8.loaded = true;
            }
            if (!g_font16.loaded) {
                CreateBuiltinFont(g_font16, 16, vga8x16);
                g_font16.charHeight = 16;
                g_font16.loaded = true;
            }
        }

        void UnloadBuiltinFonts() {
            UnloadBuiltinFont(g_font8);
            UnloadBuiltinFont(g_font16);
        }

        const RendererFont &GetFont(int64_t fontHeight) {
            if (fontHeight <= 8) {
                return g_font8.font;
            }
            return g_font16.font;
        }

    } // namespace GraphicsInternal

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

    int64_t Graphics::GetFont(int64_t imageHandle) {
        return GraphicsContext::Instance().RendererFont(imageHandle == -2147483648LL ? std::nullopt : std::make_optional(imageHandle));
    }

    void Graphics::SetFont(int64_t fontHandle, int64_t imageHandle) {
        GraphicsContext::Instance().RendererFont(fontHandle, imageHandle == -2147483648LL ? std::nullopt : std::make_optional(imageHandle));
    }

    int64_t Graphics::RendererFont(int64_t imageHandle) {
        return GetFont(imageHandle);
    }

    void Graphics::RendererFont(int64_t fontHandle, int64_t imageHandle) {
        SetFont(fontHandle, imageHandle);
    }

    int64_t Graphics::GetPrintMode(int64_t imageHandle) {
        return GraphicsContext::Instance().PrintMode(imageHandle == -2147483648LL ? std::nullopt : std::make_optional(imageHandle));
    }

    void Graphics::SetPrintMode(int64_t mode, int64_t imageHandle) {
        GraphicsContext::Instance().PrintMode(mode, imageHandle == -2147483648LL ? std::nullopt : std::make_optional(imageHandle));
    }

    int64_t Graphics::PrintMode(int64_t imageHandle) {
        return GetPrintMode(imageHandle);
    }

    void Graphics::PrintMode(int64_t mode, int64_t imageHandle) {
        SetPrintMode(mode, imageHandle);
    }

    void Graphics::PrintString(const char *text, bool newline) {
        if (!text) {
            return;
        }
        GraphicsContext::Instance().PrintString(text, newline);
    }

    void Graphics::PrintStringAt(int64_t col, int64_t row, const char *text, int64_t imageHandle) {
        if (!text) {
            return;
        }
        GraphicsContext::Instance().PrintStringAt(col, row, text, imageHandle);
    }

    void Graphics::UPrintStringAt(int64_t col, int64_t row, const char *text, int32_t utfEncoding, int64_t fontHandle, int64_t imageHandle) {
        if (!text) {
            return;
        }
        GraphicsContext::Instance().UPrintStringAt(col, row, text, utfEncoding, fontHandle, imageHandle);
    }

    int64_t Graphics::CursorCol() {
        return GraphicsContext::Instance().CursorCol();
    }

    int64_t Graphics::CursorRow() {
        return GraphicsContext::Instance().CursorRow();
    }

    int64_t Graphics::FontWidth(int64_t fontHandle) {
        return GraphicsContext::Instance().FontWidth(fontHandle);
    }

    int64_t Graphics::FontHeight(int64_t fontHandle) {
        return GraphicsContext::Instance().FontHeight(fontHandle);
    }

    int64_t Graphics::UFontHeight(int64_t fontHandle) {
        return GraphicsContext::Instance().UFontHeight(fontHandle);
    }

    int64_t Graphics::ULineSpacing(int64_t fontHandle) {
        return GraphicsContext::Instance().ULineSpacing(fontHandle);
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
            Window::Show();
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
            Window::Hide();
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
            Window::SetResizable(enabled);
        } else {
            MainLoop::RunOnMainThread([enabled]() { Graphics::SetResizable(enabled); });
        }
    }

    int32_t Graphics::GetResizeMode() {
        return GraphicsContext::Instance().GetResizeMode();
    }

    void Graphics::SetResizeMode(int32_t mode) {
        GraphicsContext::Instance().SetResizeMode(mode);
        SetResizable(mode != 0);
    }

} // namespace QBX
