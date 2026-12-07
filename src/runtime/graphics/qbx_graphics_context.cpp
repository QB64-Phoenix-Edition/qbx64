// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics_context.hpp"
#include "graphics/qbx_renderer.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_filesystem.hpp"
#include "qbx_gl.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_input_state.hpp"
#include "qbx_mainloop.hpp"
#include "qbx_unicode.hpp"
#include "window/qbx_window.hpp"

#define STB_TRUETYPE_IMPLEMENTATION
#include "graphics/stb/stb_truetype.h"

#include "fonts/vga_font.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace QBX {

    namespace {

        RenderTexture2D ToRenderTexture2D(const Renderer::RenderTexture &rt) {
            RenderTexture2D out{};
            out.id = rt.id;
            out.texture.id = rt.texture;
            out.texture.width = rt.width;
            out.texture.height = rt.height;
            out.texture.mipmaps = 1;
            out.texture.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            return out;
        }

        bool GetModeDimensions(int32_t mode, int64_t &w, int64_t &h) {
            switch (mode) {
            case 0:
                w = 640;
                h = 400;
                return true;
            case 1:
            case 7:
            case 13:
                w = 320;
                h = 200;
                return true;
            case 2:
            case 8:
                w = 640;
                h = 200;
                return true;
            case 9:
            case 10:
                w = 640;
                h = 350;
                return true;
            case 11:
            case 12:
            case 32:
            case 256:
                w = 640;
                h = 480;
                return true;
            default:
                w = 640;
                h = 480;
                return false;
            }
        }

        int32_t GetModePageCount(int32_t mode) {
            (void)mode;
            return 1;
        }

        constexpr uint32_t DefaultColor16(int32_t index) {
            constexpr uint32_t palette[16] = {
                0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF,
            };
            return palette[index & 0x0F];
        }

        std::vector<uint32_t> BuildDefaultPalette(int32_t mode) {
            std::vector<uint32_t> palette;
            if (mode == 0) {
                palette.resize(16);
                for (int32_t i = 0; i < 16; ++i) {
                    palette[static_cast<std::size_t>(i)] = DefaultColor16(i);
                }
                return palette;
            }
            int32_t count = 0;
            switch (mode) {
            case 1:
            case 10:
                count = 4;
                break;
            case 2:
            case 11:
                count = 2;
                break;
            case 7:
            case 8:
            case 9:
            case 12:
                count = 16;
                break;
            case 13:
            case 256:
                count = 256;
                break;
            default:
                count = 16;
                break;
            }
            palette.resize(static_cast<std::size_t>(count));
            for (int32_t i = 0; i < count; ++i) {
                if (i < 16) {
                    palette[static_cast<std::size_t>(i)] = DefaultColor16(i);
                } else if (i < 232) {
                    // 6x6x6 color cube for the default 256-color palette.
                    const int32_t c = i - 16;
                    static constexpr uint8_t levels[6] = {0, 51, 102, 153, 204, 255};
                    const int32_t r = levels[(c / 36) % 6];
                    const int32_t g = levels[(c / 6) % 6];
                    const int32_t b = levels[c % 6];
                    palette[static_cast<std::size_t>(i)] = PackColor(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b));
                } else {
                    // 24-entry grayscale ramp.
                    const int32_t v = (i - 232) * 255 / 23;
                    const uint32_t u = static_cast<uint32_t>(v);
                    palette[static_cast<std::size_t>(i)] = PackColor(static_cast<uint8_t>(u), static_cast<uint8_t>(u), static_cast<uint8_t>(u));
                }
            }
            return palette;
        }

        void ScrollTextBuffer(std::vector<TextCell> &buffer, int64_t cols, int64_t rows, uint8_t fg, uint8_t bg) {
            for (int64_t row = 1; row < rows; ++row) {
                std::copy(buffer.begin() + row * cols, buffer.begin() + (row + 1) * cols, buffer.begin() + (row - 1) * cols);
            }
            std::fill(buffer.begin() + (rows - 1) * cols, buffer.end(), TextCell{' ', fg, bg});
        }

        [[maybe_unused]] constexpr uint32_t TextColorArgb(uint8_t index) {
            constexpr uint32_t palette[16] = {
                0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF,
            };
            return palette[index & 0x0F];
        }

        inline uint32_t PaletteEntryToU32(const std::vector<uint32_t> &palette, uint8_t index) {
            if (index < palette.size()) {
                return palette[index];
            }
            return PackColor(0, 0, 0);
        }

        inline void UpdateTextColors(GraphicsContext::ImageState &state) {
            const uint8_t fgIndex = static_cast<uint8_t>(state.textFg & 0x0F);
            const uint8_t bgIndex = static_cast<uint8_t>((state.textBg & 0x07) | (state.blinkEnabled ? 0 : ((state.textFg & 0x10) ? 8 : 0)));
            state.foregroundColor = PaletteEntryToU32(state.palette, fgIndex);
            state.backgroundColor = PaletteEntryToU32(state.palette, bgIndex);
        }

    } // namespace

    static void SetWindowSizeProgrammatic(int width, int height) {
        MainLoop::RunOnMainThread([width, height]() { Window::SetSize(width, height); });
        InputState::ResetResizeBaseline(width, height);
    }

    static const GraphicsContext::CachedGlyph *GetOrCacheUnicodeGlyph(const GraphicsContext::FontData &fd, char32_t cp) {
        if (fd.ttfData.empty()) {
            return nullptr;
        }

        std::lock_guard<std::mutex> lock(fd.unicodeMutex);
        auto it = fd.unicodeGlyphs.find(cp);
        if (it != fd.unicodeGlyphs.end()) {
            return &it->second;
        }

        stbtt_fontinfo info{};
        if (!stbtt_InitFont(&info, fd.ttfData.data(), 0)) {
            return nullptr;
        }

        float scale = stbtt_ScaleForMappingEmToPixels(&info, static_cast<float>(fd.baseSize));
        int advanceX = 0, leftSideBearing = 0;
        stbtt_GetCodepointHMetrics(&info, static_cast<int>(cp), &advanceX, &leftSideBearing);

        int ix0, iy0, ix1, iy1;
        stbtt_GetCodepointBitmapBox(&info, static_cast<int>(cp), scale, scale, &ix0, &iy0, &ix1, &iy1);

        int gw = ix1 - ix0;
        int gh = iy1 - iy0;

        GraphicsContext::CachedGlyph cg;
        const float rawAdvance = static_cast<float>(advanceX) * scale;
        if (fd.monospace) {
            cg.advanceX = static_cast<float>(fd.cellWidth);
            cg.offsetX = ix0 + (fd.cellWidth / 2) - (static_cast<int32_t>(std::lround(rawAdvance)) / 2);
        } else {
            cg.advanceX = rawAdvance;
            cg.offsetX = ix0;
        }
        cg.offsetY = iy0;
        cg.width = gw;
        cg.height = gh;

        if (gw > 0 && gh > 0) {
            cg.bitmap.resize(static_cast<std::size_t>(gw * gh));
            stbtt_MakeCodepointBitmap(&info, cg.bitmap.data(), gw, gh, gw, scale, scale, static_cast<int>(cp));
        }

        fd.unicodeGlyphs[cp] = std::move(cg);
        return &fd.unicodeGlyphs[cp];
    }

    static void DrawTextCodepointCpu(Image &dst, const GraphicsContext::FontData &fd, const GraphicsContext::CachedGlyph *cg, int32_t codepoint, int32_t x,
                                     int32_t y, Color color, Color bgColor, int64_t printMode, bool blend) {
        int32_t dstX, dstY, gw, gh;
        const uint8_t *srcAlphaBytes = nullptr;

        if (cg) {
            dstX = x + cg->offsetX;
            dstY = y + cg->offsetY;
            gw = cg->width;
            gh = cg->height;
            if (gw <= 0 || gh <= 0 || cg->bitmap.empty())
                return;
            srcAlphaBytes = cg->bitmap.data();
        } else {
            int32_t index = codepoint;
            if (index < 0 || index >= fd.glyphCount)
                index = '?';
            if (index < 0 || index >= fd.glyphCount)
                return;

            const GlyphInfo &g = fd.font.glyphs[index];
            const Rectangle &r = fd.font.recs[index];
            dstX = x + g.offsetX;
            dstY = y + g.offsetY;
            gw = static_cast<int32_t>(r.width);
            gh = static_cast<int32_t>(r.height);

            if (gw <= 0 || gh <= 0 || fd.atlas.data == nullptr || fd.atlas.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)
                return;
        }

        const uint8_t *src = static_cast<const uint8_t *>(fd.atlas.data);
        const int32_t atlasW = cg ? 0 : fd.atlas.width;
        const int32_t atlasH = cg ? 0 : fd.atlas.height;
        const int32_t srcX0 = cg ? 0 : static_cast<int32_t>(fd.font.recs[codepoint >= 0 && codepoint < fd.glyphCount ? codepoint : '?'].x);
        const int32_t srcY0 = cg ? 0 : static_cast<int32_t>(fd.font.recs[codepoint >= 0 && codepoint < fd.glyphCount ? codepoint : '?'].y);

        for (int32_t gy = 0; gy < gh; ++gy) {
            const int32_t sy = srcY0 + gy;
            if (!cg && (sy < 0 || sy >= atlasH))
                continue;
            for (int32_t gx = 0; gx < gw; ++gx) {
                const int32_t sx = srcX0 + gx;
                if (!cg && (sx < 0 || sx >= atlasW))
                    continue;

                uint8_t a = 0;
                if (cg) {
                    a = srcAlphaBytes[gy * gw + gx];
                } else {
                    const uint8_t *p = src + (static_cast<std::size_t>(sy) * atlasW + sx) * 4;
                    a = p[3];
                }

                switch (printMode) {
                case 1: { // _KEEPBACKGROUND (mode 1): transparent background
                    if (a == 0) {
                        continue;
                    }
                    Color srcColor;
                    if (a == 255) {
                        srcColor = color;
                    } else {
                        srcColor = Color{
                            static_cast<uint8_t>((static_cast<uint32_t>(color.r) * a) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(color.g) * a) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(color.b) * a) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(color.a) * a) / 255u),
                        };
                    }
                    DrawPixel(dst, dstX + gx, dstY + gy, srcColor, blend);
                    break;
                }
                case 2: { // _ONLYBACKGROUND (mode 2): transparent text, background drawn
                    if (a == 255) {
                        continue;
                    }
                    const uint8_t invA = static_cast<uint8_t>(255u - a);
                    Color srcColor;
                    if (invA == 255) {
                        srcColor = bgColor;
                    } else {
                        srcColor = Color{
                            static_cast<uint8_t>((static_cast<uint32_t>(bgColor.r) * invA) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(bgColor.g) * invA) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(bgColor.b) * invA) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(bgColor.a) * invA) / 255u),
                        };
                    }
                    DrawPixel(dst, dstX + gx, dstY + gy, srcColor, blend);
                    break;
                }
                case 3: // _FILLBACKGROUND (mode 3, default): fill both text and background
                default: {
                    Color srcColor;
                    if (a == 255) {
                        srcColor = color;
                    } else if (a == 0) {
                        srcColor = bgColor;
                    } else {
                        const uint32_t fgWeight = static_cast<uint32_t>(a);
                        const uint32_t bgWeight = 255u - fgWeight;
                        srcColor = Color{
                            static_cast<uint8_t>((static_cast<uint32_t>(color.r) * fgWeight + static_cast<uint32_t>(bgColor.r) * bgWeight) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(color.g) * fgWeight + static_cast<uint32_t>(bgColor.g) * bgWeight) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(color.b) * fgWeight + static_cast<uint32_t>(bgColor.b) * bgWeight) / 255u),
                            static_cast<uint8_t>((static_cast<uint32_t>(color.a) * fgWeight + static_cast<uint32_t>(bgColor.a) * bgWeight) / 255u),
                        };
                    }
                    DrawPixel(dst, dstX + gx, dstY + gy, srcColor, blend);
                    break;
                }
                }
            }
        }
    }

    static void DrawUnicodeTextStringCpu(Image &dst, const GraphicsContext::FontData &fd, const std::u32string &text, int32_t x, int32_t y, Color color,
                                         Color bgColor, int64_t printMode, bool blend, int32_t lineAdvance) {
        if (text.empty())
            return;

        int32_t cursorX = x;
        int32_t cursorY = y;
        char32_t prev = 0;

        stbtt_fontinfo info{};
        bool infoValid = false;
        float scale = 0.0f;
        if (!fd.monospace && !fd.ttfData.empty()) {
            infoValid = stbtt_InitFont(&info, fd.ttfData.data(), 0) != 0;
            if (infoValid)
                scale = stbtt_ScaleForMappingEmToPixels(&info, static_cast<float>(fd.baseSize));
        }

        for (char32_t ch : text) {
            if (ch == '\n') {
                cursorX = x;
                cursorY += lineAdvance;
                prev = 0;
                continue;
            }
            if (ch == '\r')
                continue;

            const GraphicsContext::CachedGlyph *cg = GetOrCacheUnicodeGlyph(fd, ch);
            if (cg) {
                float advance = cg->advanceX;
                if (prev != 0 && infoValid) {
                    const int kern = stbtt_GetCodepointKernAdvance(&info, static_cast<int>(prev), static_cast<int>(ch));
                    advance += kern * scale;
                }
                const int32_t drawX = cursorX;
                const int32_t drawY = cursorY + fd.uAscent;
                DrawTextCodepointCpu(dst, fd, cg, static_cast<int32_t>(ch), drawX, drawY, color, bgColor, printMode, blend);
                cursorX += static_cast<int32_t>(std::lround(advance));
            } else {
                // Fallback to basic CP437 mapping if no TTF data (e.g. m_font16)
                int32_t mappedCh = '?';
                for (int32_t i = 0; i < 256; i++) {
                    if (QBX::Graphics::GetUnicodeForAscii(static_cast<uint8_t>(i)) == static_cast<uint32_t>(ch)) {
                        mappedCh = i;
                        break;
                    }
                }
                int32_t index = (mappedCh < fd.glyphCount) ? static_cast<int32_t>(mappedCh) : '?';
                if (index >= 0 && index < fd.glyphCount) {
                    const GlyphInfo &g = fd.font.glyphs[index];
                    const int32_t drawX = cursorX;
                    const int32_t drawY = cursorY + fd.uAscent;
                    DrawTextCodepointCpu(dst, fd, nullptr, index, drawX, drawY, color, bgColor, printMode, blend);
                    cursorX += static_cast<int32_t>(std::lround(g.advanceX));
                }
            }
            prev = ch;
        }
    }

    static void DrawTextStringCpu(Image &dst, const GraphicsContext::FontData &fd, const char *text, int32_t x, int32_t y, Color color, Color bgColor,
                                  int64_t printMode, bool blend, int32_t lineAdvance) {
        if (!text) {
            return;
        }

        int32_t cursorX = x;
        int32_t cursorY = y;
        int32_t prev = -1;

        stbtt_fontinfo info{};
        bool infoValid = false;
        float scale = 0.0f;
        if (!fd.monospace && !fd.ttfData.empty()) {
            infoValid = stbtt_InitFont(&info, fd.ttfData.data(), 0) != 0;
            if (infoValid) {
                scale = stbtt_ScaleForMappingEmToPixels(&info, static_cast<float>(fd.baseSize));
            }
        }

        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (ch == '\n') {
                cursorX = x;
                cursorY += lineAdvance;
                prev = -1;
                continue;
            }
            if (ch == '\r') {
                continue;
            }

            if (ch >= 127 && !fd.ttfData.empty()) {
                if (const GraphicsContext::CachedGlyph *cg = GetOrCacheUnicodeGlyph(fd, static_cast<char32_t>(ch))) {
                    float advance = cg->advanceX;
                    if (prev >= 0 && infoValid) {
                        const int kern = stbtt_GetCodepointKernAdvance(&info, prev, static_cast<int32_t>(ch));
                        advance += kern * scale;
                    }
                    const int32_t drawX = cursorX;
                    const int32_t drawY = cursorY + fd.ascent;
                    DrawTextCodepointCpu(dst, fd, cg, static_cast<int32_t>(ch), drawX, drawY, color, bgColor, printMode, blend);
                    cursorX += static_cast<int32_t>(std::lround(advance));
                    prev = static_cast<int32_t>(ch);
                    continue;
                }
            }

            int32_t index = (ch < fd.glyphCount) ? static_cast<int32_t>(ch) : '?';
            if (index < 0 || index >= fd.glyphCount) {
                index = '?';
            }
            if (index >= 0 && index < fd.glyphCount) {
                const GlyphInfo &g = fd.font.glyphs[index];
                float advance = g.advanceX;
                if (prev >= 0 && infoValid) {
                    const int kern = stbtt_GetCodepointKernAdvance(&info, prev, ch);
                    advance += kern * scale;
                }
                const int32_t drawX = cursorX;
                const int32_t drawY = cursorY + fd.ascent;
                DrawTextCodepointCpu(dst, fd, nullptr, index, drawX, drawY, color, bgColor, printMode, blend);
                cursorX += static_cast<int32_t>(std::lround(advance));
            }
            prev = static_cast<int32_t>(ch);
        }
    }

    static int32_t AdjustLastGlyphWidth(int32_t advRounded, int32_t width, int32_t offsetX) {
        int32_t adjust = advRounded;
        if (adjust < width) {
            adjust = width;
        }
        if (offsetX > 0 && (width + offsetX) > adjust) {
            adjust = width + offsetX;
        }
        if (offsetX < 0) {
            adjust += -offsetX;
        }
        return adjust;
    }

    static int64_t MeasureUnicodeText(const GraphicsContext::FontData &fd, const std::u32string &text) {
        if (text.empty())
            return 0;
        float total = 0.0f;
        char32_t prev = 0;
        bool hasLast = false;
        float lastAdvance = 0.0f;
        int32_t lastWidth = 0;
        int32_t lastOffsetX = 0;
        stbtt_fontinfo info{};
        bool infoValid = false;
        float scale = 0.0f;
        if (!fd.monospace && !fd.ttfData.empty()) {
            infoValid = stbtt_InitFont(&info, fd.ttfData.data(), 0) != 0;
            if (infoValid)
                scale = stbtt_ScaleForMappingEmToPixels(&info, static_cast<float>(fd.baseSize));
        }

        for (char32_t ch : text) {
            const GraphicsContext::CachedGlyph *cg = GetOrCacheUnicodeGlyph(fd, ch);
            if (cg) {
                float advance = cg->advanceX;
                if (prev != 0 && infoValid) {
                    const int kern = stbtt_GetCodepointKernAdvance(&info, static_cast<int>(prev), static_cast<int>(ch));
                    advance += kern * scale;
                }
                total += static_cast<float>(std::lround(advance));
                hasLast = true;
                lastAdvance = advance;
                lastWidth = cg->width;
                lastOffsetX = cg->offsetX;
            } else {
                int32_t mappedCh = '?';
                for (int32_t i = 0; i < 256; i++) {
                    if (QBX::Graphics::GetUnicodeForAscii(static_cast<uint8_t>(i)) == static_cast<uint32_t>(ch)) {
                        mappedCh = i;
                        break;
                    }
                }
                int32_t index = (mappedCh < fd.glyphCount) ? static_cast<int32_t>(mappedCh) : '?';
                if (index >= 0 && index < fd.glyphCount) {
                    const GlyphInfo &g = fd.font.glyphs[index];
                    total += static_cast<float>(std::lround(g.advanceX));
                    hasLast = true;
                    lastAdvance = g.advanceX;
                    lastWidth = static_cast<int32_t>(fd.font.recs[index].width);
                    lastOffsetX = g.offsetX;
                }
            }
            prev = ch;
        }
        if (!fd.monospace && hasLast) {
            const int32_t advRounded = static_cast<int32_t>(std::lround(lastAdvance));
            total += static_cast<float>(AdjustLastGlyphWidth(advRounded, lastWidth, lastOffsetX) - advRounded);
        }
        return static_cast<int64_t>(std::lround(total));
    }

    static int64_t MeasureText(const GraphicsContext::FontData &fd, const char *text) {
        if (!text) {
            return 0;
        }

        float total = 0.0f;
        int32_t prev = -1;
        bool hasLast = false;
        float lastAdvance = 0.0f;
        int32_t lastWidth = 0;
        int32_t lastOffsetX = 0;
        stbtt_fontinfo info{};
        bool infoValid = false;
        float scale = 0.0f;
        if (!fd.monospace && !fd.ttfData.empty()) {
            infoValid = stbtt_InitFont(&info, fd.ttfData.data(), 0) != 0;
            if (infoValid) {
                scale = stbtt_ScaleForMappingEmToPixels(&info, static_cast<float>(fd.baseSize));
            }
        }

        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (ch >= 127 && !fd.ttfData.empty()) {
                if (const GraphicsContext::CachedGlyph *cg = GetOrCacheUnicodeGlyph(fd, static_cast<char32_t>(ch))) {
                    float advance = cg->advanceX;
                    if (prev >= 0 && infoValid) {
                        const int kern = stbtt_GetCodepointKernAdvance(&info, prev, static_cast<int32_t>(ch));
                        advance += kern * scale;
                    }
                    total += static_cast<float>(std::lround(advance));
                    hasLast = true;
                    lastAdvance = advance;
                    lastWidth = cg->width;
                    lastOffsetX = cg->offsetX;
                    prev = static_cast<int32_t>(ch);
                    continue;
                }
            }

            int32_t index = (ch < fd.glyphCount) ? static_cast<int32_t>(ch) : '?';
            if (index < 0 || index >= fd.glyphCount) {
                index = '?';
            }
            if (index >= 0 && index < fd.glyphCount) {
                const GlyphInfo &g = fd.font.glyphs[index];
                float advance = g.advanceX;
                if (prev >= 0 && infoValid) {
                    const int kern = stbtt_GetCodepointKernAdvance(&info, prev, ch);
                    advance += kern * scale;
                }
                total += static_cast<float>(std::lround(advance));
                hasLast = true;
                lastAdvance = advance;
                lastWidth = static_cast<int32_t>(fd.font.recs[index].width);
                lastOffsetX = g.offsetX;
            }
            prev = static_cast<int32_t>(ch);
        }
        if (!fd.monospace && hasLast) {
            const int32_t advRounded = static_cast<int32_t>(std::lround(lastAdvance));
            total += static_cast<float>(AdjustLastGlyphWidth(advRounded, lastWidth, lastOffsetX) - advRounded);
        }

        return static_cast<int64_t>(std::lround(total));
    }

    GraphicsContext &GraphicsContext::Instance() {
        static GraphicsContext s_instance;
        return s_instance;
    }

    void GraphicsContext::CreateBuiltinFont(FontData &bf, int32_t charHeight, const unsigned char *data, int32_t horizScale) {
        constexpr int32_t gridCols = 16;
        constexpr int32_t gridRows = 16;
        const int32_t charWidth = 8 * (horizScale > 0 ? horizScale : 1);
        const int32_t atlasW = gridCols * charWidth;
        const int32_t atlasH = gridRows * charHeight;

        Image atlas = CreateImage(atlasW, atlasH, ColorTransparent);
        for (int32_t ch = 0; ch < 256; ++ch) {
            const int32_t gridCol = ch % gridCols;
            const int32_t gridRow = ch / gridCols;
            for (int32_t row = 0; row < charHeight; ++row) {
                const uint8_t bits = static_cast<uint8_t>(data[ch * charHeight + row]);
                for (int32_t bit = 0; bit < 8; ++bit) {
                    if ((bits & (0x80 >> bit)) != 0) {
                        const int32_t baseX = gridCol * charWidth + bit * horizScale;
                        const int32_t y = gridRow * charHeight + row;
                        for (int32_t sx = 0; sx < horizScale; ++sx) {
                            DrawPixel(atlas, baseX + sx, y, ColorToBgra(ColorWhite), false);
                        }
                    }
                }
            }
        }

        bf.glyphStorage = std::make_unique<GlyphInfo[]>(256);
        bf.recStorage = std::make_unique<Rectangle[]>(256);
        ::RendererFont &font = bf.font;
        font.baseSize = charHeight;
        font.glyphCount = 256;
        font.glyphPadding = 0;
        if (m_rendererInitialized) {
            font.texture.id = Renderer::LoadTextureFromImage(ToRendererImage(atlas));
        } else {
            font.texture.id = 0;
        }
        font.texture.width = atlas.width;
        font.texture.height = atlas.height;
        font.texture.mipmaps = 1;
        font.texture.format = atlas.format;
        bf.atlas = atlas;

        font.glyphs = bf.glyphStorage.get();
        font.recs = bf.recStorage.get();

        for (int32_t ch = 0; ch < 256; ++ch) {
            const int32_t gridCol = ch % gridCols;
            const int32_t gridRow = ch / gridCols;
            font.glyphs[ch].value = ch;
            font.glyphs[ch].offsetX = 0;
            font.glyphs[ch].offsetY = 0;
            font.glyphs[ch].advanceX = static_cast<float>(charWidth);
            font.recs[ch].x = static_cast<float>(gridCol * charWidth);
            font.recs[ch].y = static_cast<float>(gridRow * charHeight);
            font.recs[ch].width = static_cast<float>(charWidth);
            font.recs[ch].height = static_cast<float>(charHeight);
        }

        bf.baseSize = charHeight;
        bf.uFontHeight = charHeight;
        bf.lineSpacing = charHeight;
        bf.fontWidth = charWidth;
        bf.cellWidth = charWidth;
        bf.charHeight = charHeight;
        bf.ascent = 0;
        bf.uAscent = 0;
        bf.glyphCount = 256;
        bf.monospace = true;
        bf.loaded = true;
    }

    void GraphicsContext::LoadBuiltinFonts() {
        if (!m_font8.loaded) {
            CreateBuiltinFont(m_font8, 8, vga8x8, 1);
        }
        if (!m_font9.loaded) {
            CreateBuiltinFont(m_font9, 8, vga8x8, 2);
        }
        if (!m_font14.loaded) {
            CreateBuiltinFont(m_font14, 14, vga8x14, 1);
        }
        if (!m_font15.loaded) {
            CreateBuiltinFont(m_font15, 14, vga8x14, 2);
        }
        if (!m_font16.loaded) {
            CreateBuiltinFont(m_font16, 16, vga8x16, 1);
        }
        if (!m_font17.loaded) {
            CreateBuiltinFont(m_font17, 16, vga8x16, 2);
        }
    }

    void GraphicsContext::InitializeHardwareLayers() {
        if (m_hardwareLayerHandle != 0) {
            return;
        }
        m_hardwareLayerHandle = ImageHandleFromIndex(AcquireImageSlot());
        m_hardware1LayerHandle = ImageHandleFromIndex(AcquireImageSlot());
        const std::size_t hwIndex = ImageHandleToIndex(m_hardwareLayerHandle);
        const std::size_t hw1Index = ImageHandleToIndex(m_hardware1LayerHandle);
        m_imageModes[hwIndex] = 33;
        m_imageStates[hwIndex].mode = 33;
        m_imageModes[hw1Index] = 33;
        m_imageStates[hw1Index].mode = 33;
    }

    static void FreeFontData(GraphicsContext::FontData &bf) {
        if (bf.font.texture.id != 0) {
            const uint32_t texId = bf.font.texture.id;
            MainLoop::RunOnMainThread([texId]() { Renderer::UnloadTexture(texId); });
        }
        bf.font = ::RendererFont{};
        bf.glyphStorage.reset();
        bf.recStorage.reset();
        FreeImageData(bf.atlas);
        bf.ttfData.clear();
        bf.baseSize = 0;
        bf.uFontHeight = 0;
        bf.lineSpacing = 0;
        bf.fontWidth = 0;
        bf.cellWidth = 0;
        bf.charHeight = 0;
        bf.ascent = 0;
        bf.glyphCount = 0;
        bf.monospace = false;
        bf.loaded = false;
    }

    void GraphicsContext::UnloadBuiltinFonts() {
        if (m_font8.loaded) {
            FreeFontData(m_font8);
        }
        if (m_font9.loaded) {
            FreeFontData(m_font9);
        }
        if (m_font14.loaded) {
            FreeFontData(m_font14);
        }
        if (m_font15.loaded) {
            FreeFontData(m_font15);
        }
        if (m_font16.loaded) {
            FreeFontData(m_font16);
        }
        if (m_font17.loaded) {
            FreeFontData(m_font17);
        }
        for (auto &pair : m_loadedFonts) {
            FreeFontData(*pair.second);
        }
        m_loadedFonts.clear();
        m_nextFontHandle = 256;
    }

    const GraphicsContext::FontData *GraphicsContext::GetFontData(int64_t fontHandle) {
        EnsureBuiltinFontsLoaded();
        switch (fontHandle) {
        case 8:
            return m_font8.loaded ? &m_font8 : nullptr;
        case 9:
            return m_font9.loaded ? &m_font9 : nullptr;
        case 14:
            return m_font14.loaded ? &m_font14 : nullptr;
        case 15:
            return m_font15.loaded ? &m_font15 : nullptr;
        case 16:
            return m_font16.loaded ? &m_font16 : nullptr;
        case 17:
            return m_font17.loaded ? &m_font17 : nullptr;
        default:
            break;
        }
        auto it = m_loadedFonts.find(fontHandle);
        return it != m_loadedFonts.end() ? it->second.get() : nullptr;
    }

    void GraphicsContext::EnsureBuiltinFontsLoaded() {
        if (!m_font8.loaded) {
            LoadBuiltinFonts();
        }
    }

    void GraphicsContext::EnsureFontTexture(FontData &fd) {
        if (fd.font.texture.id == 0 && m_rendererInitialized && fd.atlas.data != nullptr) {
            fd.font.texture.id = Renderer::LoadTextureFromImage(ToRendererImage(fd.atlas));
            fd.font.texture.width = fd.atlas.width;
            fd.font.texture.height = fd.atlas.height;
            fd.font.texture.mipmaps = 1;
            fd.font.texture.format = fd.atlas.format;
        }
    }

    Color GraphicsContext::GetTextColor(uint32_t attr, const ImageState &state) const {
        uint32_t argb = attr;
        if (attr < static_cast<uint32_t>(state.palette.size())) {
            argb = state.palette[attr];
        }
        return ColorToBgra(argb);
    }

    void GraphicsContext::Init() {
        if (m_active.load()) {
            return;
        }

        if (Console::IsConsoleOnly()) {
            Error::Raise();
            return;
        }

        if (MainLoop::IsMainThread()) {
            EnsureDefaultScreenPage();

            if (!Window::Initialize(640, 480, m_title.empty() ? "QBX64" : m_title.c_str(), m_initiallyHidden, m_resizable)) {
                Error::Raise();
                return;
            }
            InputState::ResetResizeBaseline(-1, -1);
            Renderer::Init(640, 480);
            m_rendererInitialized = true;

            LoadBuiltinFonts();

            m_suppressAutoCreate.store(false);
            m_active.store(true);

            // If _ACCEPTFILEDROP was requested before the window existed, apply it now.
            AcceptFileDrop(m_acceptFileDrop.load());
            if (m_icon != 0 && m_icon != -1) {
                Graphics::SetIcon(m_icon);
            } else if (HasDefaultIcon()) {
                ApplyDefaultIcon();
            }

            const int64_t page0Handle = ImageHandleFromIndex(static_cast<std::size_t>(m_pages[0]));
            if (m_writeHandle == 0) {
                m_writeHandle = page0Handle;
            }
            if (m_readHandle == 0) {
                m_readHandle = page0Handle;
            }
            if (m_displayHandle == 0) {
                m_displayHandle = page0Handle;
            }
        } else {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Init(); });
        }
    }

    void GraphicsContext::Cleanup() {
        if (!m_active.load()) {
            return;
        }

        if (MainLoop::IsMainThread()) {
            UnloadBuiltinFonts();

            for (Texture2D &tex : m_textures) {
                if (tex.id != 0) {
                    Renderer::UnloadTexture(tex.id);
                }
            }
            m_textures.clear();
            for (RenderTexture2D &rt : m_renderTextures) {
                if (rt.id != 0) {
                    Renderer::UnloadRenderTexture({rt.id, rt.texture.id, rt.texture.width, rt.texture.height});
                }
            }
            m_renderTextures.clear();
            for (Image &img : m_images) {
                if (img.data != nullptr) {
                    FreeImageData(img);
                }
            }
            m_images.clear();
            for (Image &img : m_palettedPresentImages) {
                if (img.data != nullptr) {
                    FreeImageData(img);
                }
            }
            m_palettedPresentImages.clear();
            m_imageModes.clear();
            m_imageConsole.clear();
            m_imageStates.clear();
            m_pages.clear();
            m_freeImageIndices.clear();
            m_consoleImageHandle = 0;
            m_screenMode = -1;
            m_writeHandle = 0;
            m_readHandle = 0;
            m_displayHandle = 0;
            m_hardwareLayerHandle = 0;
            m_hardware1LayerHandle = 0;
            Renderer::Shutdown();
            m_rendererInitialized = false;
            Window::Shutdown();
            InputState::ResetResizeBaseline(-1, -1);
            m_active.store(false);
        } else {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Cleanup(); });
        }
    }

    bool GraphicsContext::IsActive() const {
        return m_active.load();
    }

    void GraphicsContext::SetActive(bool active) {
        m_active.store(active);
    }

    bool GraphicsContext::IsInitiallyHidden() const {
        return m_initiallyHidden;
    }

    void GraphicsContext::SetInitiallyHidden(bool value) {
        m_initiallyHidden = value;
    }

    bool GraphicsContext::IsSuppressAutoCreate() const {
        return m_suppressAutoCreate.load();
    }

    void GraphicsContext::SetSuppressAutoCreate(bool value) {
        m_suppressAutoCreate.store(value);
    }

    bool GraphicsContext::IsResizable() const {
        return m_resizable;
    }

    void GraphicsContext::SetResizable(bool value) {
        m_resizable = value;
    }

    int32_t GraphicsContext::GetResizeMode() const {
        return m_resizeMode.load();
    }

    void GraphicsContext::SetResizeMode(int32_t mode) {
        m_resizeMode.store(mode);
    }

    const std::string &GraphicsContext::GetTitle() const {
        return m_title;
    }

    void GraphicsContext::SetTitle(std::string title) {
        m_title = std::move(title);
        if (Window::IsInitialized()) {
            const std::string titleCopy = m_title;
            MainLoop::RunOnMainThread([&titleCopy]() {
                if (Window::IsInitialized()) {
                    Window::SetTitle(titleCopy);
                }
            });
        }
    }

    int64_t GraphicsContext::GetIcon() const {
        return m_icon;
    }

    void GraphicsContext::SetIcon(int64_t icon) {
        m_icon = icon;
    }

    std::mutex &GraphicsContext::TextMutex() {
        return m_textMutex;
    }

    std::vector<Image> &GraphicsContext::Images() {
        return m_images;
    }

    std::vector<int64_t> &GraphicsContext::ImageModes() {
        return m_imageModes;
    }

    std::vector<Texture2D> &GraphicsContext::Textures() {
        return m_textures;
    }

    std::vector<std::size_t> &GraphicsContext::FreeImageIndices() {
        return m_freeImageIndices;
    }

    std::vector<uint8_t> &GraphicsContext::ImageConsole() {
        return m_imageConsole;
    }

    std::vector<GraphicsContext::ImageState> &GraphicsContext::ImageStates() {
        return m_imageStates;
    }

    void GraphicsContext::EnsureDefaultScreenPage() {
        if (!m_pages.empty()) {
            return;
        }

        if (Console::IsConsoleOnly()) {
            // In console-only mode there is no program screen page; the
            // console image is created separately by InitializeConsoleImage.
            if (m_consoleImageHandle == 0) {
                InitializeConsoleImage();
            }
            return;
        }

        // Create a single default SCREEN 0 text page when no screen exists yet.
        if (m_screenMode < 0) {
            m_screenMode = 0;
        }
        GetPageIndex(0);

        const int64_t page0Handle = ImageHandleFromIndex(static_cast<std::size_t>(m_pages[0]));
        if (m_writeHandle == 0) {
            m_writeHandle = page0Handle;
        }
        if (m_readHandle == 0) {
            m_readHandle = page0Handle;
        }
        if (m_displayHandle == 0) {
            m_displayHandle = page0Handle;
        }
    }

    void GraphicsContext::EnsureImageSlot(std::size_t index) {
        if (index < m_images.size()) {
            return;
        }
        while (m_images.size() <= index) {
            m_images.emplace_back();
            m_imageModes.emplace_back(32);
            m_textures.emplace_back();
            m_renderTextures.emplace_back();
            m_imageConsole.push_back(0);
            m_imageStates.emplace_back();
        }
    }

    std::size_t GraphicsContext::AcquireImageSlot() {
        if (!m_freeImageIndices.empty()) {
            const std::size_t index = m_freeImageIndices.back();
            m_freeImageIndices.pop_back();
            m_imageModes[index] = 32;
            m_imageConsole[index] = 0;
            m_imageStates[index] = ImageState{};
            if (index < m_renderTextures.size()) {
                m_renderTextures[index] = RenderTexture2D{};
            }
            if (index < m_palettedPresentImages.size()) {
                m_palettedPresentImages[index] = Image{};
            }
            return index;
        }
        m_images.emplace_back();
        m_imageModes.emplace_back(32);
        m_textures.emplace_back();
        m_renderTextures.emplace_back();
        m_palettedPresentImages.emplace_back();
        m_imageConsole.push_back(0);
        m_imageStates.emplace_back();
        return m_images.size() - 1;
    }

    void GraphicsContext::ReleaseImageSlot(std::size_t index) {
        if (index >= m_images.size()) {
            return;
        }
        // ReleaseImageSlot only resets the slot and recycles the index.  The
        // caller (e.g. FreeImage, FreeScreenPages, or the per-method
        // qbx_freeimage.cpp) is responsible for unloading the Renderer image and
        // texture first.
        m_images[index] = Image{};
        m_imageModes[index] = -1;
        if (index < m_textures.size()) {
            m_textures[index] = Texture2D{};
        }
        if (index < m_renderTextures.size()) {
            m_renderTextures[index] = RenderTexture2D{};
        }
        if (index < m_palettedPresentImages.size()) {
            m_palettedPresentImages[index] = Image{};
        }
        m_imageConsole[index] = 0;
        m_imageStates[index] = ImageState{};
        m_freeImageIndices.push_back(index);
    }

    Image &GraphicsContext::GetImage(int64_t handle) {
        if (m_images.empty()) {
            EnsureDefaultScreenPage();
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_images.size() && m_imageModes[index] == 0) {
            // Text-mode pages are rendered from the text buffer, not pixel data.
            static Image s_nullImage{};
            return s_nullImage;
        }
        if (index < m_images.size() && m_images[index].data != nullptr) {
            return m_images[index];
        }
        return m_images[0];
    }

    Texture2D &GraphicsContext::GetTexture(int64_t handle) {
        if (m_textures.size() < m_images.size()) {
            m_textures.resize(m_images.size());
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_textures.size() || (index < m_imageModes.size() && m_imageModes[index] == 0)) {
            static Texture2D s_nullTexture{};
            return s_nullTexture;
        }
        Texture2D &tex = m_textures[index];
        if (tex.id == 0 && index < m_images.size() && m_images[index].data != nullptr) {
            if (index < m_imageModes.size() && IsPalettedMode(m_imageModes[index])) {
                UpdatePalettedTexture(index);
            } else {
                const Image &src = m_images[index];
                tex.id = Renderer::LoadTextureFromImage(ToRendererImage(src));
                tex.width = src.width;
                tex.height = src.height;
                tex.mipmaps = 1;
                tex.format = src.format;
            }
        }
        return tex;
    }

    RenderTexture2D &GraphicsContext::GetRenderTexture(int64_t handle) {
        if (m_renderTextures.size() < m_images.size()) {
            m_renderTextures.resize(m_images.size());
        }
        const std::size_t index = ImageHandleToIndex(handle);
        static RenderTexture2D s_nullRenderTexture{};
        if (index >= m_renderTextures.size()) {
            return s_nullRenderTexture;
        }
        return m_renderTextures[index];
    }

    GraphicsContext::ImageState &GraphicsContext::GetImageState(int64_t handle) {
        if (m_imageStates.empty()) {
            EnsureDefaultScreenPage();
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageStates.size()) {
            return m_imageStates[index];
        }
        return m_imageStates[0];
    }

    const GraphicsContext::ImageState &GraphicsContext::GetImageState(int64_t handle) const {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageStates.size()) {
            return m_imageStates[index];
        }
        static const ImageState s_defaultState{};
        return s_defaultState;
    }

    int64_t GraphicsContext::GetMode(int64_t handle) const {
        if (m_imageModes.empty()) {
            return 32;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageModes.size()) {
            return m_imageModes[index];
        }
        return m_imageModes[0];
    }

    void GraphicsContext::SetMode(int64_t handle, int64_t mode) {
        GetImageState(handle); // ensure storage exists
        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_imageModes.size()) {
            m_imageModes[index] = mode;
            m_imageStates[index].mode = mode;
        }
    }

    void GraphicsContext::Window(int64_t handle, bool screen, float x1, float y1, float x2, float y2) {
        ImageState &state = GetImageState(handle);
        state.hasWindow = true;
        state.windowScreen = screen;
        state.windowX1 = x1;
        state.windowY1 = y1;
        state.windowX2 = x2;
        state.windowY2 = y2;
    }

    void GraphicsContext::ResetWindow(int64_t handle) {
        ImageState &state = GetImageState(handle);
        state.hasWindow = false;
    }

    void GraphicsContext::View(int64_t handle, bool screen, int32_t x1, int32_t y1, int32_t x2, int32_t y2, std::optional<uint32_t> fill,
                               std::optional<uint32_t> border) {
        ImageState &state = GetImageState(handle);
        state.hasView = true;
        state.viewScreen = screen;
        state.viewMinX = std::min(x1, x2);
        state.viewMaxX = std::max(x1, x2);
        state.viewMinY = std::min(y1, y2);
        state.viewMaxY = std::max(y1, y2);

        const std::size_t index = ImageHandleToIndex(handle);
        if (index < m_images.size()) {
            Image &img = m_images[index];
            if (img.data != nullptr) {
                const int32_t minX = state.viewMinX;
                const int32_t maxX = state.viewMaxX;
                const int32_t minY = state.viewMinY;
                const int32_t maxY = state.viewMaxY;
                if (fill.has_value()) {
                    if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                        const uint8_t fillIndex = ResolveColorIndex(fill.value(), state.palette);
                        for (int32_t y = minY; y <= maxY; ++y) {
                            for (int32_t x = minX; x <= maxX; ++x) {
                                DrawPixel(img, x, y, fillIndex);
                            }
                        }
                    } else {
                        const bool blend = state.blendEnabled;
                        const Color c = GetQbcColor(fill.value());
                        for (int32_t y = minY; y <= maxY; ++y) {
                            for (int32_t x = minX; x <= maxX; ++x) {
                                DrawPixel(img, x, y, c, blend);
                            }
                        }
                    }
                }
                if (border.has_value()) {
                    if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                        const uint8_t borderIndex = ResolveColorIndex(border.value(), state.palette);
                        DrawRectangleOutline(img, minX - 1, minY - 1, maxX - minX + 3, maxY - minY + 3, borderIndex);
                    } else {
                        const Color c = GetQbcColor(border.value());
                        DrawRectangleOutline(img, minX - 1, minY - 1, maxX - minX + 3, maxY - minY + 3, c, state.blendEnabled);
                    }
                }
            }
        }
    }

    void GraphicsContext::ResetView(int64_t handle) {
        ImageState &state = GetImageState(handle);
        state.hasView = false;
    }

    void GraphicsContext::ViewPrint(int64_t handle, int64_t topLine, int64_t bottomLine) {
        ImageState &state = GetImageState(handle);
        if (state.mode != 0) {
            return;
        }
        if (topLine < 1) {
            topLine = 1;
        }
        if (bottomLine > state.textRows) {
            bottomLine = state.textRows;
        }
        if (topLine > bottomLine) {
            std::swap(topLine, bottomLine);
        }
        state.hasViewPrint = true;
        state.viewPrintTop = topLine;
        state.viewPrintBottom = bottomLine;
    }

    void GraphicsContext::ResetViewPrint(int64_t handle) {
        ImageState &state = GetImageState(handle);
        state.hasViewPrint = false;
        state.viewPrintTop = 1;
        state.viewPrintBottom = state.textRows;
    }

    [[nodiscard]] float GraphicsContext::PMap(int64_t handle, float coord, int32_t mode) const {
        const ImageState &state = GetImageState(handle);
        if (!state.hasWindow) {
            return coord;
        }

        const std::size_t index = ImageHandleToIndex(handle);
        int32_t sizeX = 0;
        int32_t sizeY = 0;
        int32_t offsetX = 0;
        int32_t offsetY = 0;
        if (state.hasView && (state.windowScreen || !state.viewScreen)) {
            sizeX = state.viewMaxX - state.viewMinX;
            sizeY = state.viewMaxY - state.viewMinY;
            if (state.windowScreen && state.viewScreen) {
                offsetX = state.viewMinX;
                offsetY = state.viewMinY;
            }
        } else if (index < m_images.size() && m_images[index].data != nullptr) {
            sizeX = m_images[index].width - 1;
            sizeY = m_images[index].height - 1;
        } else {
            return coord;
        }

        const float winX1 = state.windowX1;
        const float winY1 = state.windowY1;
        const float winX2 = state.windowX2;
        const float winY2 = state.windowY2;
        const float winDX = winX2 - winX1;
        const float winDY = winY2 - winY1;

        switch (mode) {
        case 0: // window x -> drawing-system x
            if (winDX == 0.0f) {
                return static_cast<float>(offsetX);
            }
            return static_cast<float>(std::lround((coord - winX1) * static_cast<float>(sizeX) / winDX + static_cast<float>(offsetX)));
        case 1: // window y -> drawing-system y
            if (winDY == 0.0f) {
                return static_cast<float>(offsetY);
            }
            return static_cast<float>(std::lround((coord - winY1) * static_cast<float>(sizeY) / winDY + static_cast<float>(offsetY)));
        case 2: // drawing-system x -> window x
            if (sizeX == 0) {
                return winX1;
            }
            return static_cast<float>(std::lround(winX1 + (coord - static_cast<float>(offsetX)) * winDX / static_cast<float>(sizeX)));
        case 3: // drawing-system y -> window y
            if (sizeY == 0) {
                return winY1;
            }
            return static_cast<float>(std::lround(winY1 + (coord - static_cast<float>(offsetY)) * winDY / static_cast<float>(sizeY)));
        default:
            return coord;
        }
    }

    int64_t GraphicsContext::ImageHandleFromIndex(std::size_t index) const {
        // Public image handles are valid only when less than -1.  Map internal
        // index 0 to -2, 1 to -3, etc., so every valid handle is < -1.
        return -(static_cast<int64_t>(index) + 2);
    }

    std::size_t GraphicsContext::ImageHandleToIndex(int64_t handle) const {
        if (handle == 0) {
            if (!m_pages.empty() && m_pages[0] >= 0) {
                return static_cast<std::size_t>(m_pages[0]);
            }
            if (m_consoleImageHandle != 0) {
                return m_consoleImageIndex;
            }
            return 0;
        }
        if (handle > 0) {
            // Positive values are page numbers.
            if (static_cast<std::size_t>(handle) < m_pages.size()) {
                const int64_t pageIndex = m_pages[static_cast<std::size_t>(handle)];
                if (pageIndex >= 0) {
                    return static_cast<std::size_t>(pageIndex);
                }
            }
            return 0;
        }
        // Negative handles (valid when < -1) map to internal indices.
        const int64_t idx = -handle - 2;
        if (idx >= 0 && static_cast<std::size_t>(idx) < m_images.size()) {
            return static_cast<std::size_t>(idx);
        }
        return 0;
    }

    bool GraphicsContext::IsImageHandleValid(int64_t handle) const {
        if (handle == -1 || handle >= 0) {
            return false;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size()) {
            return false;
        }
        if (m_imageModes[index] == 0 || m_imageModes[index] == 33) {
            return true;
        }
        return m_images[index].data != nullptr;
    }

    bool GraphicsContext::IsHardwareImage(int64_t handle) const {
        if (handle == -1 || handle >= 0) {
            return false;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_imageModes.size()) {
            return false;
        }
        return m_imageModes[index] == 33;
    }

    std::size_t GraphicsContext::GetPageIndex(int64_t pageNumber) {
        if (pageNumber < 0) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }

        if (pageNumber == 0 && m_pages.empty() && Console::IsConsoleOnly()) {
            if (m_consoleImageHandle == 0) {
                InitializeConsoleImage();
            }
            return m_consoleImageIndex;
        }

        if (static_cast<std::size_t>(pageNumber) >= m_pages.size()) {
            m_pages.resize(static_cast<std::size_t>(pageNumber) + 1, -1);
        }
        int64_t &idx = m_pages[static_cast<std::size_t>(pageNumber)];
        if (idx == -1) {
            int64_t w = 80;
            int64_t h = 25;
            int32_t bpp = 0;
            if (!m_pages.empty() && m_pages[0] != -1) {
                const std::size_t ref = static_cast<std::size_t>(m_pages[0]);
                w = m_imageStates[ref].width;
                h = m_imageStates[ref].height;
                bpp = static_cast<int32_t>(m_imageModes[ref]);
            } else if (m_screenMode > 0) {
                if (!GetModeDimensions(m_screenMode, w, h)) {
                    w = 640;
                    h = 480;
                }
                bpp = (m_screenMode == 256) ? 256 : 32;
            }
            if (m_screenMode < 0) {
                m_screenMode = 0;
            }
            if (bpp == 0) {
                idx = static_cast<int64_t>(CreateTextSurface(w, h));
            } else {
                const int64_t handle = NewImage(w, h, bpp);
                idx = static_cast<int64_t>(ImageHandleToIndex(handle));
            }
            m_imageStates[static_cast<std::size_t>(idx)].isScreenPage = true;
        }
        if (idx < 0) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        return static_cast<std::size_t>(idx);
    }

    int64_t GraphicsContext::ResolveHandle(int64_t handle) {
        if (handle == 0 || handle > 0) {
            return ImageHandleFromIndex(GetPageIndex(handle));
        }
        // Negative handles are direct internal index references.
        if (IsImageHandleValid(handle)) {
            return handle;
        }
        Error::Raise(Error::Code::InvalidHandle);
        return 0;
    }

    int64_t GraphicsContext::InitializeConsoleImage() {
        if (m_consoleImageHandle != 0) {
            return m_consoleImageHandle;
        }
        m_consoleImageIndex = m_images.empty() ? 0 : AcquireImageSlot();
        CreateTextSurfaceAt(m_consoleImageIndex, 80, 25);
        m_imageConsole[m_consoleImageIndex] = 1;
        m_imageStates[m_consoleImageIndex].isConsole = true;
        m_consoleImageHandle = ImageHandleFromIndex(m_consoleImageIndex);
        return m_consoleImageHandle;
    }

    int64_t GraphicsContext::ConsoleImageHandle() const {
        return m_consoleImageHandle;
    }

    bool GraphicsContext::IsConsoleImage(int64_t handle) const {
        const std::size_t index = ImageHandleToIndex(handle);
        return index < m_imageConsole.size() && m_imageConsole[index] != 0;
    }

    int64_t GraphicsContext::HardwareLayerHandle() {
        if (m_hardwareLayerHandle == 0 && !m_images.empty()) {
            InitializeHardwareLayers();
        }
        return m_hardwareLayerHandle;
    }

    int64_t GraphicsContext::Hardware1LayerHandle() {
        if (m_hardware1LayerHandle == 0 && !m_images.empty()) {
            InitializeHardwareLayers();
        }
        return m_hardware1LayerHandle;
    }

    int64_t GraphicsContext::GetScreenMode() const {
        return m_screenMode;
    }

    void GraphicsContext::FreeScreenPages() {
        for (int64_t idx : m_pages) {
            if (idx < 0) {
                continue;
            }
            const std::size_t index = static_cast<std::size_t>(idx);
            if (m_keepPage0 && index == static_cast<std::size_t>(m_pages[0])) {
                // A user image promoted to the screen by SCREEN <handle> is no longer
                // owned as a screen page once the screen changes.
                m_imageStates[index].isScreenPage = false;
                continue;
            }
            if (index < m_images.size() && (m_images[index].data != nullptr || m_imageModes[index] == 0)) {
                if (m_imageConsole[index] == 0 && !m_imageStates[index].isConsole) {
                    if (m_images[index].data != nullptr) {
                        FreeImageData(m_images[index]);
                    }
                    if (index < m_palettedPresentImages.size() && m_palettedPresentImages[index].data != nullptr) {
                        FreeImageData(m_palettedPresentImages[index]);
                    }
                    if (index < m_textures.size() && m_textures[index].id != 0) {
                        MainLoop::RunOnMainThread([tex = m_textures[index]]() { Renderer::UnloadTexture(tex.id); });
                    }
                    ReleaseImageSlot(index);
                }
            }
        }
        m_pages.clear();
        m_keepPage0 = false;
    }

    void GraphicsContext::CreateTextSurfaceAt(std::size_t index, int64_t cols, int64_t rows) {
        EnsureImageSlot(index);

        // Allocate a tiny placeholder image so legacy GetWidth/GetHeight helpers
        // (which check img.data) see the slot as valid.  The mode is 0, so
        // GetImage and Present use the text buffer rather than the pixel data.
        Image img = CreateImage(1, 1, ColorTransparent);
        m_images[index] = img;
        m_textures[index] = Texture2D{};
        m_imageModes[index] = 0;

        ImageState &state = m_imageStates[index];
        state = ImageState{};
        state.mode = 0;
        state.textCols = cols;
        state.textRows = rows;
        state.fontWidth = m_fontWidth;
        state.fontHeight = m_fontHeight;
        state.textFg = 7;
        state.textBg = 0;
        state.blinkEnabled = true;
        state.blendEnabled = false;
        state.palette = GraphicsContext::DefaultPalette(0);
        state.textBuffer.assign(static_cast<std::size_t>(cols * rows), TextCell{' ', 7, 0});
        state.width = cols;
        state.height = rows;
        UpdateTextColors(state);
    }

    std::size_t GraphicsContext::CreateTextSurface(int64_t cols, int64_t rows) {
        const std::size_t index = AcquireImageSlot();
        CreateTextSurfaceAt(index, cols, rows);
        return index;
    }

    void GraphicsContext::CreateScreenPagesForMode(int32_t mode) {
        int64_t w = 0;
        int64_t h = 0;
        int32_t bpp = mode;
        if (mode == 0) {
            w = 80;
            h = 25;
            bpp = 0;
        } else {
            if (!GetModeDimensions(mode, w, h)) {
                w = 640;
                h = 480;
            }
        }

        const int32_t pageCount = GetModePageCount(mode);
        m_pages.assign(pageCount, -1);

        for (int32_t i = 0; i < pageCount; ++i) {
            std::size_t index = 0;
            if (mode == 0) {
                index = CreateTextSurface(w, h);
            } else {
                const int64_t handle = NewImage(w, h, bpp);
                if (handle == 0) {
                    Error::Raise();
                    return;
                }
                index = ImageHandleToIndex(handle);
            }
            m_pages[static_cast<std::size_t>(i)] = static_cast<int64_t>(index);
            m_imageStates[index].isScreenPage = true;
        }
    }

    void GraphicsContext::Screen(std::optional<int32_t> mode, std::optional<int32_t> activePage, std::optional<int32_t> visualPage) {
        if (Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { Screen(mode, activePage, visualPage); });
            return;
        }

        if (Console::IsConsoleOnly()) {
            // SCREEN 0 (or a no-argument SCREEN call) is a no-op in console-only mode;
            // any other mode is illegal when only the terminal is available.
            if (!mode.has_value() || mode.value() == 0) {
                return;
            }
            Error::Raise();
            return;
        }

        if (mode.has_value() && !m_active.load()) {
            Init();
        }

        if (!m_active.load() && (activePage.has_value() || visualPage.has_value())) {
            Error::Raise();
            return;
        }

        if (mode.has_value()) {
            const int32_t m = mode.value();
            if (m == 0) {
                FreeScreenPages();
                m_screenMode = 0;
                m_keepPage0 = false;
                CreateScreenPagesForMode(0);
                const std::size_t index0 = static_cast<std::size_t>(m_pages[0]);
                const ImageState &state = m_imageStates[index0];
                SetWindowSizeProgrammatic(static_cast<int>(state.textCols * state.fontWidth), static_cast<int>(state.textRows * state.fontHeight));
                m_writeHandle = ImageHandleFromIndex(index0);
                m_readHandle = m_writeHandle;
                m_displayHandle = m_writeHandle;
            } else if (m > 0) {
                FreeScreenPages();
                m_screenMode = m;
                m_keepPage0 = false;
                CreateScreenPagesForMode(m);
                const std::size_t index0 = static_cast<std::size_t>(m_pages[0]);
                const int64_t w = m_imageStates[index0].width;
                const int64_t h = m_imageStates[index0].height;
                SetWindowSizeProgrammatic(static_cast<int>(w), static_cast<int>(h));
                m_writeHandle = ImageHandleFromIndex(index0);
                m_readHandle = m_writeHandle;
                m_displayHandle = m_writeHandle;
            } else {
                const int64_t handle = static_cast<int64_t>(m);
                if (!IsImageHandleValid(handle)) {
                    Error::Raise(Error::Code::InvalidHandle);
                    return;
                }
                FreeScreenPages();
                const std::size_t index = ImageHandleToIndex(handle);
                m_screenMode = m_imageModes[index];
                m_pages.push_back(static_cast<int64_t>(index));
                m_imageStates[index].isScreenPage = true;
                m_keepPage0 = true; // do not free the user-owned image when the next SCREEN statement runs
                int64_t w = m_images[index].width;
                int64_t h = m_images[index].height;
                if (m_imageModes[index] == 0) {
                    w = m_imageStates[index].textCols * m_imageStates[index].fontWidth;
                    h = m_imageStates[index].textRows * m_imageStates[index].fontHeight;
                }
                SetWindowSizeProgrammatic(static_cast<int>(w), static_cast<int>(h));
                const int64_t internalHandle = ImageHandleFromIndex(index);
                m_writeHandle = internalHandle;
                m_readHandle = internalHandle;
                m_displayHandle = internalHandle;
            }
        }

        if (activePage.has_value() || visualPage.has_value()) {
            int64_t maxPage = 0;
            if (activePage.has_value() && activePage.value() > maxPage) {
                maxPage = activePage.value();
            }
            if (visualPage.has_value() && visualPage.value() > maxPage) {
                maxPage = visualPage.value();
            }
            // validatepage() semantics: ensure all pages from 0 to maxPage exist by
            // cloning page 0's dimensions, mode and font.
            ResolveHandle(maxPage);
            if (activePage.has_value() && !Error::IsPending()) {
                m_writeHandle = ResolveHandle(activePage.value());
                m_readHandle = m_writeHandle;
            }
            if (visualPage.has_value() && !Error::IsPending()) {
                m_displayHandle = ResolveHandle(visualPage.value());
            }
        }
    }

    void GraphicsContext::PCopy(int64_t src, int64_t dst) {
        if (Error::IsPending()) {
            return;
        }

        const std::size_t srcIndex = ImageHandleToIndex(ResolveHandle(src));
        const std::size_t dstIndex = ImageHandleToIndex(ResolveHandle(dst));

        if (srcIndex >= m_images.size() || dstIndex >= m_images.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        if (m_imageModes[srcIndex] != m_imageModes[dstIndex]) {
            Error::Raise();
            return;
        }

        if (m_imageModes[srcIndex] == 0) {
            CopyTextCells(srcIndex, dstIndex);
        } else {
            if (m_images[srcIndex].width != m_images[dstIndex].width || m_images[srcIndex].height != m_images[dstIndex].height) {
                Error::Raise();
                return;
            }
            CopyImagePixels(srcIndex, dstIndex);
        }
    }

    void GraphicsContext::Dest(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        m_writeHandle = ResolveHandle(handle);
    }

    void GraphicsContext::Source(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        m_readHandle = ResolveHandle(handle);
    }

    int64_t GraphicsContext::GetDest() const {
        return m_writeHandle;
    }

    int64_t GraphicsContext::GetSource() const {
        return m_readHandle;
    }

    int64_t GraphicsContext::GetDisplayHandle() const {
        return m_displayHandle;
    }

    void GraphicsContext::SetDisplayHandle(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        if (handle == 0 || IsImageHandleValid(handle)) {
            m_displayHandle = handle;
        } else {
            Error::Raise(Error::Code::InvalidHandle);
        }
    }

    void GraphicsContext::Present() {
        if (!m_active.load()) {
            return;
        }

        if (IsConsoleImage(m_displayHandle)) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Present(); });
            return;
        }

        auto computePresentRect = [](int32_t surfW, int32_t surfH, int32_t winW, int32_t winH, int32_t rmode, int32_t fsMode, float outRect[4]) {
            if (fsMode == 2 && surfW > 0 && surfH > 0) {
                const float scale = std::min(static_cast<float>(winW) / static_cast<float>(surfW), static_cast<float>(winH) / static_cast<float>(surfH));
                const float dstW = static_cast<float>(surfW) * scale;
                const float dstH = static_cast<float>(surfH) * scale;
                outRect[0] = (static_cast<float>(winW) - dstW) * 0.5f;
                outRect[1] = (static_cast<float>(winH) - dstH) * 0.5f;
                outRect[2] = dstW;
                outRect[3] = dstH;
            } else if (fsMode == 1 || rmode >= 2) {
                outRect[0] = 0.0f;
                outRect[1] = 0.0f;
                outRect[2] = static_cast<float>(winW);
                outRect[3] = static_cast<float>(winH);
            } else {
                outRect[0] = 0.0f;
                outRect[1] = 0.0f;
                outRect[2] = static_cast<float>(surfW);
                outRect[3] = static_cast<float>(surfH);
            }
        };

        const int32_t fsMode = Window::GetFullscreen();
        const bool fsSmooth = Window::GetFullscreenSmooth() != 0;
        const int32_t rmode = m_resizeMode.load();
        const bool useScaled = (fsMode > 0) || (rmode >= 2);
        const bool useSmooth = (fsMode > 0) ? fsSmooth : (rmode == 3);

        if (IsTextMode(m_displayHandle)) {
            std::lock_guard<std::mutex> lock(m_textMutex);
            const std::size_t index = ImageHandleToIndex(m_displayHandle);
            if (index >= m_imageStates.size()) {
                return;
            }
            const ImageState &state = m_imageStates[index];
            const FontData *fd = GetFontData(state.fontHandle);
            if (fd == nullptr || !fd->loaded) {
                fd = &m_font16;
            }
            FontData *mutableFd = const_cast<FontData *>(fd);
            EnsureFontTexture(*mutableFd);
            const ::RendererFont &font = mutableFd->font;
            const int32_t cellW = static_cast<int32_t>(state.fontWidth);
            const int32_t cellH = static_cast<int32_t>(state.fontHeight);
            const int32_t virtW = static_cast<int32_t>(state.textCols * cellW);
            const int32_t virtH = static_cast<int32_t>(state.textRows * cellH);

            int32_t winW = virtW;
            int32_t winH = virtH;
            if (useScaled) {
                auto ws = Window::Size();
                winW = std::max(1, static_cast<int32_t>(ws.x));
                winH = std::max(1, static_cast<int32_t>(ws.y));
            }

            float dstRect[4] = {};
            computePresentRect(virtW, virtH, winW, winH, rmode, fsMode, dstRect);

            const auto effectiveFg = [](uint8_t fg) { return static_cast<uint8_t>(fg & 0x0F); };
            const auto effectiveBg = [&state](uint8_t fg, uint8_t bg) {
                return static_cast<uint8_t>((bg & 0x07) | (state.blinkEnabled ? 0 : ((fg & 0x10) ? 8 : 0)));
            };
            const Color defaultBg = GetTextColor(effectiveBg(state.textFg, state.textBg), state);

            Renderer::SetViewport(winW, winH);
            Renderer::BeginFrame();
            Renderer::Clear(ColorBlack);
            const int32_t vpW = std::max(1, static_cast<int32_t>(std::lround(dstRect[2])));
            const int32_t vpH = std::max(1, static_cast<int32_t>(std::lround(dstRect[3])));
            const int32_t vpX = static_cast<int32_t>(std::lround(dstRect[0]));
            const int32_t vpY = winH - (static_cast<int32_t>(std::lround(dstRect[1])) + vpH);
            Renderer::SetViewportRect(vpX, vpY, vpW, vpH, virtW, virtH);
            Renderer::DrawRectangle(0, 0, virtW, virtH, BgraColorToValue(defaultBg));

            for (int64_t row = 0; row < state.textRows; ++row) {
                for (int64_t col = 0; col < state.textCols; ++col) {
                    const TextCell &cell = state.textBuffer[static_cast<std::size_t>(row * state.textCols + col)];
                    const int32_t x = static_cast<int32_t>(col * cellW);
                    const int32_t y = static_cast<int32_t>(row * cellH);

                    const Color cellBg = GetTextColor(effectiveBg(cell.fg(), cell.bg()), state);
                    if (cellBg.r != defaultBg.r || cellBg.g != defaultBg.g || cellBg.b != defaultBg.b || cellBg.a != defaultBg.a) {
                        Renderer::DrawRectangle(x, y, cellW, cellH, BgraColorToValue(cellBg));
                    }

                    if (cell.ch() != ' ' && cell.ch() != 0) {
                        Renderer::DrawTextCodepoint(font, static_cast<int32_t>(cell.ch()), static_cast<float>(x), static_cast<float>(y + fd->ascent),
                                                    static_cast<float>(cellH), BgraColorToValue(GetTextColor(effectiveFg(cell.fg()), state)));
                    }
                }
            }

            if (state.cursorVisible && state.cursorRow >= 1 && state.cursorRow <= state.textRows && state.cursorCol >= 1 && state.cursorCol <= state.textCols) {
                const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
                if (((ms / 250) % 2) == 0) {
                    const TextCell &curCell = state.textBuffer[static_cast<std::size_t>((state.cursorRow - 1) * state.textCols + (state.cursorCol - 1))];
                    const Color curFg = GetTextColor(effectiveFg(curCell.fg()), state);
                    const int32_t cx = static_cast<int32_t>((state.cursorCol - 1) * cellW);
                    const int32_t curH = std::min<int32_t>(2, cellH);
                    const int32_t cy = static_cast<int32_t>(state.cursorRow * cellH) - curH;
                    Renderer::DrawRectangle(cx, cy, cellW, curH, BgraColorToValue(curFg));
                }
            }

            Renderer::EndFrame();
            Window::SwapBuffers();
            m_imageStates[index].textDirty = false;
        } else {
            const std::size_t displayIndex = ImageHandleToIndex(m_displayHandle);
            Image &img = GetImage(m_displayHandle);
            Texture2D &tex = GetTexture(m_displayHandle);
            if (tex.id != 0 && img.data != nullptr) {
                if (displayIndex < m_imageModes.size() && IsPalettedMode(m_imageModes[displayIndex])) {
                    UpdatePalettedTexture(displayIndex);
                } else {
                    Renderer::UpdateTexture(tex.id, 0, 0, img.width, img.height, img.data, img.format);
                }
            }

            std::vector<int32_t> order;
            {
                std::lock_guard<std::mutex> lock(m_displayOrderMutex);
                order = m_displayOrder;
            }

            // Ensure hardware layer surfaces are sized to the display surface before
            // the render batch is opened by BeginFrame().
            if (m_hardwareLayerHandle == 0) {
                InitializeHardwareLayers();
            }

            const int64_t displayW = GetWidth(m_displayHandle);
            const int64_t displayH = GetHeight(m_displayHandle);
            EnsureHardwareLayerSize(m_hardwareLayerHandle, displayW, displayH);
            EnsureHardwareLayerSize(m_hardware1LayerHandle, displayW, displayH);

            int32_t winW = static_cast<int32_t>(displayW);
            int32_t winH = static_cast<int32_t>(displayH);
            if (useScaled) {
                auto ws = Window::Size();
                winW = std::max(1, static_cast<int32_t>(ws.x));
                winH = std::max(1, static_cast<int32_t>(ws.y));
            }

            Renderer::SetViewport(winW, winH);
            Renderer::BeginFrame();
            Renderer::Clear(ColorBlack);

            float dstRect[4] = {};
            computePresentRect(static_cast<int32_t>(displayW), static_cast<int32_t>(displayH), winW, winH, rmode, fsMode, dstRect);

            for (int32_t layer : order) {
                switch (layer) {
                case static_cast<int32_t>(DisplayLayer::Software): { // _SOFTWARE
                    if (tex.id != 0) {
                        Renderer::SetTextureFilter(tex.id, useSmooth);
                        const float src[4] = {0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height)};
                        if (useScaled) {
                            Renderer::DrawTextureScaled(tex.id, tex.width, tex.height, src, dstRect, ColorWhite);
                        } else {
                            Renderer::DrawTexture(tex.id, tex.width, tex.height, src, 0.0f, 0.0f, ColorWhite);
                        }
                    }
                    break;
                }
                case static_cast<int32_t>(DisplayLayer::Hardware): { // _HARDWARE
                    RenderTexture2D &rt = GetRenderTexture(m_hardwareLayerHandle);
                    if (rt.id != 0) {
                        Renderer::SetTextureFilter(rt.texture.id, useSmooth);
                        const float src[4] = {0.0f, 0.0f, static_cast<float>(rt.texture.width), -static_cast<float>(rt.texture.height)};
                        if (useScaled) {
                            Renderer::DrawTextureScaled(rt.texture.id, rt.texture.width, rt.texture.height, src, dstRect, ColorWhite);
                        } else {
                            Renderer::DrawTexture(rt.texture.id, rt.texture.width, rt.texture.height, src, 0.0f, 0.0f, ColorWhite);
                        }
                    }
                    break;
                }
                case static_cast<int32_t>(DisplayLayer::Hardware1): { // _HARDWARE1
                    RenderTexture2D &rt = GetRenderTexture(m_hardware1LayerHandle);
                    if (rt.id != 0) {
                        Renderer::SetTextureFilter(rt.texture.id, useSmooth);
                        const float src[4] = {0.0f, 0.0f, static_cast<float>(rt.texture.width), -static_cast<float>(rt.texture.height)};
                        if (useScaled) {
                            Renderer::DrawTextureScaled(rt.texture.id, rt.texture.width, rt.texture.height, src, dstRect, ColorWhite);
                        } else {
                            Renderer::DrawTexture(rt.texture.id, rt.texture.width, rt.texture.height, src, 0.0f, 0.0f, ColorWhite);
                        }
                    }
                    break;
                }
                case static_cast<int32_t>(DisplayLayer::GlRender): // _GLRENDER
                    QBX::Gl::Render();
                    Renderer::Restore2DState();
                    break;
                }
            }
            Renderer::EndFrame();
            Window::SwapBuffers();

            // _DISPLAY automatically clears the primary surface's depth buffer.
            auto displayDepth = GetDepthBuffer(m_displayHandle);
            if (displayDepth.data != nullptr) {
                std::fill(displayDepth.data, displayDepth.data + static_cast<std::size_t>(displayDepth.width) * static_cast<std::size_t>(displayDepth.height),
                          0.0f);
            }
        }
    }

    void GraphicsContext::SetDisplayOrder(const std::vector<int32_t> &layers) {
        std::vector<int32_t> filtered;
        filtered.reserve(layers.size());
        for (int32_t layer : layers) {
            if (layer >= 0 && layer <= 3) {
                filtered.push_back(layer);
            }
        }
        std::lock_guard<std::mutex> lock(m_displayOrderMutex);
        m_displayOrder = filtered.empty() ? std::vector<int32_t>{
                                                static_cast<int32_t>(DisplayLayer::Software),
                                                static_cast<int32_t>(DisplayLayer::Hardware),
                                                static_cast<int32_t>(DisplayLayer::GlRender),
                                                static_cast<int32_t>(DisplayLayer::Hardware1),
                                            }
                                            : filtered;
    }

    std::vector<int32_t> GraphicsContext::GetDisplayOrder() const {
        std::lock_guard<std::mutex> lock(m_displayOrderMutex);
        return m_displayOrder;
    }

    bool GraphicsContext::AutoDisplay() const {
        return m_autoDisplay.load();
    }

    void GraphicsContext::SetAutoDisplay(bool enabled) {
        m_autoDisplay.store(enabled);
    }

    int64_t GraphicsContext::GetWidth(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0)) {
            return 0;
        }
        if (m_imageModes[index] == 0) {
            return m_imageStates[index].textCols;
        }
        return static_cast<int64_t>(m_images[index].width);
    }

    int64_t GraphicsContext::GetHeight(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0)) {
            return 0;
        }
        if (m_imageModes[index] == 0) {
            return m_imageStates[index].textRows;
        }
        return static_cast<int64_t>(m_images[index].height);
    }

    int64_t GraphicsContext::GetPixelSize(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0)) {
            return 0;
        }
        if (m_imageModes[index] == 0) {
            return 0;
        }
        const Image &img = m_images[index];
        if (img.width <= 0 || img.height <= 0) {
            return 0;
        }
        const int64_t bytes = static_cast<int64_t>(QBX::GetPixelDataSize(img.width, img.height, img.format)) /
                              (static_cast<int64_t>(img.width) * static_cast<int64_t>(img.height));
        return bytes > 0 ? bytes : 0;
    }

    bool GraphicsContext::IsPalettedMode(int64_t mode) {
        return mode != 0 && mode != 32 && mode != 33;
    }

    int32_t GraphicsContext::GetModePixelSize(int64_t mode) {
        if (mode == 0) {
            return 0;
        }
        if (mode == 32 || mode == 33) {
            return 4;
        }
        return 1;
    }

    int32_t GraphicsContext::GetPaletteSize(int64_t mode) {
        switch (mode) {
        case 0:
            return 16;
        case 1:
        case 10:
            return 4;
        case 2:
        case 11:
            return 2;
        case 7:
        case 8:
        case 9:
        case 12:
            return 16;
        case 13:
        case 256:
            return 256;
        default:
            return 16;
        }
    }

    std::vector<uint32_t> GraphicsContext::DefaultPalette(int64_t mode) {
        return BuildDefaultPalette(static_cast<int32_t>(mode));
    }

    void GraphicsContext::SetBlendEnabled(int64_t handle, bool enabled) {
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const int64_t pixelSize = GetPixelSize(target);
        if (pixelSize != 4) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        ImageState &state = GetImageState(target);
        state.blendEnabled = enabled;
    }

    bool GraphicsContext::GetBlendEnabled(int64_t handle) {
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const int64_t pixelSize = GetPixelSize(target);
        if (pixelSize != 4) {
            return false;
        }
        ImageState &state = GetImageState(target);
        return state.blendEnabled;
    }

    void GraphicsContext::DepthBuffer(int32_t mode, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }

        if (handle == -1) {
            handle = m_writeHandle;
        }

        const int64_t resolved = ResolveHandle(handle);
        if (Error::IsPending()) {
            return;
        }

        const int64_t pixelSize = GetPixelSize(resolved);
        if (pixelSize != 4) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        ImageState &state = GetImageState(resolved);
        if (mode == 3) { // _CLEAR
            if (state.depthBuffer) {
                std::fill(state.depthBuffer->begin(), state.depthBuffer->end(), 0.0f);
            }
            return;
        }

        switch (mode) {
        case 0:
            state.depthBufferMode = DepthBufferMode::Off;
            break;
        case 1:
            state.depthBufferMode = DepthBufferMode::On;
            break;
        case 2:
            state.depthBufferMode = DepthBufferMode::Locked;
            break;
        default:
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
    }

    GraphicsContext::DepthBufferInfo GraphicsContext::GetDepthBuffer(int64_t handle) {
        if (handle == -1) {
            handle = m_writeHandle;
        }

        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_imageStates.size()) {
            return {};
        }

        ImageState &state = m_imageStates[index];
        if (state.depthBufferMode == DepthBufferMode::Off) {
            return {nullptr, 0, 0, DepthBufferMode::Off};
        }

        if (index >= m_images.size() || m_images[index].data == nullptr || m_images[index].width <= 0 || m_images[index].height <= 0) {
            return {nullptr, 0, 0, state.depthBufferMode};
        }

        const Image &img = m_images[index];
        const std::size_t count = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
        if (!state.depthBuffer) {
            state.depthBuffer.emplace(count, 0.0f);
        } else if (state.depthBuffer->size() != count) {
            state.depthBuffer->assign(count, 0.0f);
        }

        return {state.depthBuffer->data(), img.width, img.height, state.depthBufferMode};
    }

    void GraphicsContext::SetBlinkEnabled(bool enabled) {
        if (Error::IsPending()) {
            return;
        }
        ImageState &state = GetImageState(m_writeHandle);
        state.blinkEnabled = enabled;
        if (state.mode == 0) {
            UpdateTextColors(state);
        }
    }

    bool GraphicsContext::IsBlinkEnabled() const {
        if (Error::IsPending()) {
            return true;
        }
        const ImageState &state = GetImageState(m_writeHandle);
        return state.blinkEnabled;
    }

    bool GraphicsContext::IsTextMode(int64_t handle) const {
        return GetMode(handle) == 0;
    }

    void GraphicsContext::PaletteColor(int32_t attribute, uint32_t newColor, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        ImageState &state = m_imageStates[index];
        if ((!IsPalettedMode(state.mode) && state.mode != 0) || attribute < 0 || attribute >= static_cast<int32_t>(state.palette.size())) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        state.palette[static_cast<std::size_t>(attribute)] = newColor;
        if (state.mode == 0) {
            UpdateTextColors(state);
            state.textDirty = true;
        }
    }

    void GraphicsContext::ResetPalette(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        ImageState &state = m_imageStates[index];
        state.palette = DefaultPalette(state.mode);
        if (state.mode == 0) {
            UpdateTextColors(state);
            state.textDirty = true;
        }
    }

    void GraphicsContext::PaletteUsing(const void *data, size_t elementSize, bool isSigned, int64_t availableCount, int64_t count, int64_t handle) {
        if (Error::IsPending() || !data || availableCount <= 0) {
            return;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        ImageState &state = m_imageStates[index];
        if (!IsPalettedMode(state.mode) && state.mode != 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        int64_t totalCount = count;
        if (totalCount < 0 || totalCount > availableCount) {
            totalCount = availableCount;
        }

        const int64_t paletteCapacity = static_cast<int64_t>(state.palette.size());
        if (totalCount > paletteCapacity) {
            totalCount = paletteCapacity;
        }

        bool changed = false;
        for (int64_t i = 0; i < totalCount; ++i) {
            uint64_t rawVal = 0;
            int64_t signedVal = 0;
            switch (elementSize) {
            case 1:
                rawVal = reinterpret_cast<const uint8_t *>(data)[i];
                signedVal = isSigned ? reinterpret_cast<const int8_t *>(data)[i] : static_cast<int64_t>(rawVal);
                break;
            case 2:
                rawVal = reinterpret_cast<const uint16_t *>(data)[i];
                signedVal = isSigned ? reinterpret_cast<const int16_t *>(data)[i] : static_cast<int64_t>(rawVal);
                break;
            case 4:
                rawVal = reinterpret_cast<const uint32_t *>(data)[i];
                signedVal = isSigned ? reinterpret_cast<const int32_t *>(data)[i] : static_cast<int64_t>(rawVal);
                break;
            case 8:
                rawVal = reinterpret_cast<const uint64_t *>(data)[i];
                signedVal = reinterpret_cast<const int64_t *>(data)[i];
                break;
            default:
                return;
            }

            if (signedVal == -1) {
                continue;
            }

            state.palette[static_cast<std::size_t>(i)] = static_cast<uint32_t>(rawVal);
            changed = true;
        }

        if (changed && state.mode == 0) {
            UpdateTextColors(state);
            state.textDirty = true;
        }
    }

    uint32_t GraphicsContext::PaletteColor(int32_t attribute, int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        const ImageState &state = m_imageStates[index];
        if ((!IsPalettedMode(state.mode) && state.mode != 0) || attribute < 0 || attribute >= static_cast<int32_t>(state.palette.size())) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return state.palette[static_cast<std::size_t>(attribute)];
    }

    void GraphicsContext::ClearColor(std::optional<uint32_t> color, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        ImageState &state = m_imageStates[index];
        if (color.has_value()) {
            state.clearColor = color.value();
        } else {
            state.clearColor.reset();
        }
    }

    int64_t GraphicsContext::ClearColor(int64_t handle) const {
        if (Error::IsPending()) {
            return -1;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return -1;
        }
        const ImageState &state = m_imageStates[index];
        if (state.clearColor.has_value()) {
            return static_cast<int64_t>(state.clearColor.value());
        }
        return -1;
    }

    bool GraphicsContext::HasClearColor(int64_t handle) const {
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            return false;
        }
        return m_imageStates[index].clearColor.has_value();
    }

    void GraphicsContext::SetAlpha(uint8_t alpha, std::optional<uint32_t> color1, std::optional<uint32_t> color2, int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size() || index >= m_images.size() || index >= m_imageModes.size()) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        const int64_t mode = m_imageModes[index];
        if (mode != 32 && mode != 33) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        Image &img = m_images[index];
        if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        uint32_t *pixels = static_cast<uint32_t *>(img.data);
        const std::size_t count = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);

        if (!color1.has_value()) {
            for (std::size_t i = 0; i < count; ++i) {
                pixels[i] = (pixels[i] & 0x00FFFFFF) | (static_cast<uint32_t>(alpha) << 24);
            }
        } else if (color1.has_value() && !color2.has_value()) {
            const uint32_t c1 = color1.value();
            for (std::size_t i = 0; i < count; ++i) {
                if (pixels[i] == c1) {
                    pixels[i] = (c1 & 0x00FFFFFF) | (static_cast<uint32_t>(alpha) << 24);
                }
            }
        } else {
            const uint32_t c1 = color1.value();
            const uint32_t c2 = color2.value();

            uint8_t minR = std::min(static_cast<uint8_t>(c1 & 0xFF), static_cast<uint8_t>(c2 & 0xFF));
            uint8_t maxR = std::max(static_cast<uint8_t>(c1 & 0xFF), static_cast<uint8_t>(c2 & 0xFF));
            uint8_t minG = std::min(static_cast<uint8_t>((c1 >> 8) & 0xFF), static_cast<uint8_t>((c2 >> 8) & 0xFF));
            uint8_t maxG = std::max(static_cast<uint8_t>((c1 >> 8) & 0xFF), static_cast<uint8_t>((c2 >> 8) & 0xFF));
            uint8_t minB = std::min(static_cast<uint8_t>((c1 >> 16) & 0xFF), static_cast<uint8_t>((c2 >> 16) & 0xFF));
            uint8_t maxB = std::max(static_cast<uint8_t>((c1 >> 16) & 0xFF), static_cast<uint8_t>((c2 >> 16) & 0xFF));
            uint8_t minA = std::min(static_cast<uint8_t>((c1 >> 24) & 0xFF), static_cast<uint8_t>((c2 >> 24) & 0xFF));
            uint8_t maxA = std::max(static_cast<uint8_t>((c1 >> 24) & 0xFF), static_cast<uint8_t>((c2 >> 24) & 0xFF));

            for (std::size_t i = 0; i < count; ++i) {
                uint32_t pixel = pixels[i];
                uint8_t r = pixel & 0xFF;
                uint8_t g = (pixel >> 8) & 0xFF;
                uint8_t b = (pixel >> 16) & 0xFF;
                uint8_t a = (pixel >> 24) & 0xFF;

                if (r >= minR && r <= maxR && g >= minG && g <= maxG && b >= minB && b <= maxB && a >= minA && a <= maxA) {
                    pixels[i] = (pixel & 0x00FFFFFF) | (static_cast<uint32_t>(alpha) << 24);
                }
            }
        }

        if (index < m_textures.size() && m_textures[index].id != 0) {
            MainLoop::RunOnMainThread([this, index]() {
                if (index < m_textures.size() && m_textures[index].id != 0 && m_images[index].data != nullptr) {
                    const Image &img = m_images[index];
                    Renderer::UpdateTexture(m_textures[index].id, 0, 0, img.width, img.height, img.data, img.format);
                }
            });
        }
    }

    uint32_t GraphicsContext::DefaultColor(int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const std::size_t index = ImageHandleToIndex(target);
        if (index >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        return m_imageStates[index].foregroundColor;
    }

    void GraphicsContext::CopyPalette(int64_t sourceHandle, int64_t destHandle) {
        if (Error::IsPending()) {
            return;
        }
        const std::size_t srcIndex = ImageHandleToIndex(sourceHandle);
        const std::size_t dstIndex = ImageHandleToIndex(destHandle);
        if (srcIndex >= m_imageStates.size() || dstIndex >= m_imageStates.size()) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }
        const ImageState &srcState = m_imageStates[srcIndex];
        ImageState &dstState = m_imageStates[dstIndex];
        if ((!IsPalettedMode(srcState.mode) && srcState.mode != 0) || (!IsPalettedMode(dstState.mode) && dstState.mode != 0)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        dstState.palette = srcState.palette;
    }

    void GraphicsContext::UpdatePalettedTexture(std::size_t index) {
        if (index >= m_images.size() || index >= m_imageStates.size() || index >= m_imageModes.size()) {
            return;
        }
        Image &src = m_images[index];
        if (src.data == nullptr || src.format != PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            return;
        }

        if (m_palettedPresentImages.size() < m_images.size()) {
            m_palettedPresentImages.resize(m_images.size());
        }
        if (m_textures.size() < m_images.size()) {
            m_textures.resize(m_images.size());
        }

        Image &dst = m_palettedPresentImages[index];
        const int32_t w = src.width;
        const int32_t h = src.height;
        if (dst.data == nullptr || dst.width != w || dst.height != h || dst.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            if (dst.data != nullptr) {
                FreeImageData(dst);
            }
            dst = CreateImage(w, h, ColorTransparent);
        }

        const ImageState &state = m_imageStates[index];
        const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
        uint32_t *dstPixels = static_cast<uint32_t *>(dst.data);
        const std::size_t pixelCount = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
        const uint32_t *palette = state.palette.empty() ? nullptr : state.palette.data();
        const std::size_t paletteSize = state.palette.size();

        for (std::size_t i = 0; i < pixelCount; ++i) {
            const uint8_t idx = srcPixels[i];
            dstPixels[i] = (idx < paletteSize && palette != nullptr) ? palette[idx] : PackColor(0, 0, 0);
        }

        Texture2D &tex = m_textures[index];
        if (tex.id == 0) {
            tex.id = Renderer::LoadTextureFromImage(ToRendererImage(dst));
            tex.width = dst.width;
            tex.height = dst.height;
            tex.mipmaps = 1;
            tex.format = dst.format;
        } else {
            Renderer::UpdateTexture(tex.id, 0, 0, dst.width, dst.height, dst.data, dst.format);
        }
    }

    float GraphicsContext::GetDrawCursorX() const {
        return m_drawCursorX;
    }

    float GraphicsContext::GetDrawCursorY() const {
        return m_drawCursorY;
    }

    void GraphicsContext::SetDrawCursor(float x, float y) {
        m_drawCursorX = x;
        m_drawCursorY = y;
    }

    void GraphicsContext::Width(int64_t cols, int64_t rows) {
        if (Error::IsPending()) {
            return;
        }
        if (cols < 1 || rows < 1) {
            Error::Raise();
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { Width(cols, rows); });
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        {
            std::lock_guard<std::mutex> lock(m_textMutex);
            state.textCols = cols;
            state.textRows = rows;
            state.textBuffer.assign(static_cast<std::size_t>(cols * rows), TextCell{' ', state.textFg, state.textBg});
            if (state.cursorCol > cols) {
                state.cursorCol = cols;
            }
            if (state.cursorRow > rows) {
                state.cursorRow = rows;
            }
            if (state.cursorCol < 1) {
                state.cursorCol = 1;
            }
            if (state.cursorRow < 1) {
                state.cursorRow = 1;
            }
            state.textDirty = true;
        }

        SetWindowSizeProgrammatic(static_cast<int>(cols * state.fontWidth), static_cast<int>(rows * state.fontHeight));
    }

    void GraphicsContext::Locate(int64_t row, int64_t col, int32_t visible) {
        if (Error::IsPending()) {
            return;
        }
        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        if (row > 0) {
            state.cursorRow = row;
            if (state.cursorRow > state.textRows) {
                state.cursorRow = state.textRows;
            }
            if (state.cursorRow < 1) {
                state.cursorRow = 1;
            }
        }
        if (col > 0) {
            state.cursorCol = col;
            if (state.cursorCol > state.textCols) {
                state.cursorCol = state.textCols;
            }
            if (state.cursorCol < 1) {
                state.cursorCol = 1;
            }
        }
        if (visible == 0) {
            state.cursorVisible = false;
        } else if (visible > 0) {
            state.cursorVisible = true;
        }
    }

    void GraphicsContext::SetColor(int32_t fg, int32_t bg, int32_t border) {
        (void)border;
        if (Error::IsPending()) {
            return;
        }
        ImageState &state = GetImageState(m_writeHandle);
        std::lock_guard<std::mutex> lock(m_textMutex);
        if (state.mode == 0) {
            if (fg >= 0 && fg <= 255) {
                state.textFg = static_cast<uint8_t>(fg);
            }
            if (bg >= 0 && bg <= 255) {
                state.textBg = static_cast<uint8_t>(bg);
            }
            UpdateTextColors(state);
        } else {
            if (fg != -1) {
                state.foregroundColor = static_cast<uint32_t>(fg);
            }
            if (bg != -1) {
                state.backgroundColor = static_cast<uint32_t>(bg);
            }
        }
    }

    int64_t GraphicsContext::RendererFont(std::optional<int64_t> imageHandle) const {
        int64_t handle = imageHandle.value_or(m_writeHandle);
        const ImageState &state = GetImageState(handle);
        return state.fontHandle;
    }

    void GraphicsContext::RendererFont(int64_t fontHandle, std::optional<int64_t> imageHandle) {
        if (Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { RendererFont(fontHandle, imageHandle); });
            return;
        }

        const FontData *fd = GetFontData(fontHandle);
        if (fd == nullptr || !fd->loaded) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        int64_t handle = imageHandle.value_or(m_writeHandle);
        ImageState &state = GetImageState(handle);
        state.fontHandle = fontHandle;
        state.fontWidth = fd->cellWidth;
        state.fontHeight = fd->charHeight;
        state.textDirty = true;

        if (handle == 0 && state.mode == 0) {
            SetWindowSizeProgrammatic(static_cast<int>(state.textCols * state.fontWidth), static_cast<int>(state.textRows * state.fontHeight));
        }
    }

    int64_t GraphicsContext::PrintMode(std::optional<int64_t> imageHandle) const {
        if (Error::IsPending()) {
            return 0;
        }
        int64_t handle = imageHandle.value_or(m_writeHandle);
        if (!IsImageHandleValid(handle)) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }
        const ImageState &state = GetImageState(handle);
        return state.printMode;
    }

    void GraphicsContext::PrintMode(int64_t mode, std::optional<int64_t> imageHandle) {
        if (Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { PrintMode(mode, imageHandle); });
            return;
        }

        if (mode < 1 || mode > 3) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        int64_t handle = imageHandle.value_or(m_writeHandle);
        if (!IsImageHandleValid(handle)) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        ImageState &state = GetImageState(handle);
        if (state.mode == 0 && mode != 3) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        state.printMode = mode;
    }

    void GraphicsContext::PrintString(const char *text, bool newline) {
        if (!text || Error::IsPending()) {
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode != 0) {
            return;
        }

        std::lock_guard<std::mutex> lock(m_textMutex);
        const bool controlChrOff = Console::ControlChrOff();
        for (const char *p = text; *p != '\0'; ++p) {
            const unsigned char ch = static_cast<unsigned char>(*p);
            if (!controlChrOff && ch == '\n') {
                state.cursorCol = 1;
                state.cursorRow++;
                if (state.cursorRow > state.textRows) {
                    ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                    state.cursorRow = state.textRows;
                }
            } else if (!controlChrOff && ch == '\r') {
                continue;
            } else {
                if (state.cursorRow > state.textRows) {
                    ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                    state.cursorRow = state.textRows;
                }
                if (state.cursorCol > state.textCols) {
                    state.cursorCol = 1;
                    state.cursorRow++;
                    if (state.cursorRow > state.textRows) {
                        ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                        state.cursorRow = state.textRows;
                    }
                }

                const int64_t index = (state.cursorRow - 1) * state.textCols + (state.cursorCol - 1);
                state.textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, state.textFg, state.textBg};
                state.cursorCol++;
            }
        }

        if (newline) {
            state.cursorCol = 1;
            state.cursorRow++;
            if (state.cursorRow > state.textRows) {
                ScrollTextBuffer(state.textBuffer, state.textCols, state.textRows, state.textFg, state.textBg);
                state.cursorRow = state.textRows;
            }
        }

        state.textDirty = true;
    }

    void GraphicsContext::PrintStringAt(int64_t col, int64_t row, const char *text, int64_t imageHandle) {
        if (!text || Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { PrintStringAt(col, row, text, imageHandle); });
            return;
        }

        const int64_t target = (imageHandle == -1) ? m_writeHandle : imageHandle;
        if (!IsImageHandleValid(target)) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        ImageState &state = GetImageState(target);
        if (state.mode == 0) {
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
                if (currentRow < 1 || currentRow > state.textRows || currentCol < 1 || currentCol > state.textCols) {
                    currentCol++;
                    continue;
                }

                const int64_t index = (currentRow - 1) * state.textCols + (currentCol - 1);
                state.textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, state.textFg, state.textBg};
                currentCol++;
            }

            state.textDirty = true;
            return;
        }

        Image &img = GetImage(target);
        if (img.data == nullptr) {
            return;
        }

        const FontData *fd = GetFontData(state.fontHandle);
        if (fd == nullptr || !fd->loaded) {
            fd = &m_font16;
        }
        const Color textColor = GetQbcColor(state.foregroundColor);
        const Color bgColor = GetQbcColor(state.backgroundColor);
        DrawTextStringCpu(img, *fd, text, static_cast<int32_t>(col), static_cast<int32_t>(row), textColor, bgColor, state.printMode, state.blendEnabled,
                          fd->charHeight);
    }

    void GraphicsContext::UPrintStringAt(int64_t col, int64_t row, const char *text, int32_t utfEncoding, int64_t fontHandle, int64_t imageHandle) {
        if (!text || Error::IsPending()) {
            return;
        }

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread([=, this]() { UPrintStringAt(col, row, text, utfEncoding, fontHandle, imageHandle); });
            return;
        }

        const int64_t target = (imageHandle == -1) ? m_writeHandle : imageHandle;
        if (!IsImageHandleValid(target)) {
            Error::Raise(Error::Code::InvalidHandle);
            return;
        }

        ImageState &state = GetImageState(target);
        int64_t activeFont = (fontHandle < 0) ? state.fontHandle : fontHandle;
        const FontData *fd = GetFontData(activeFont);
        if (fd == nullptr || !fd->loaded) {
            fd = &m_font16;
        }

        if (state.mode == 0) {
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
                if (currentRow < 1 || currentRow > state.textRows || currentCol < 1 || currentCol > state.textCols) {
                    currentCol++;
                    continue;
                }

                const int64_t index = (currentRow - 1) * state.textCols + (currentCol - 1);
                state.textBuffer[static_cast<std::size_t>(index)] = TextCell{ch, state.textFg, state.textBg};
                currentCol++;
            }

            state.textDirty = true;
            return;
        }

        Image &img = GetImage(target);
        if (img.data == nullptr) {
            return;
        }

        const Color textColor = GetQbcColor(state.foregroundColor);
        const Color bgColor = GetQbcColor(state.backgroundColor);

        QBX::Unicode::UTF32Converter converter;
        size_t len = std::strlen(text);
        if (utfEncoding == 8) {
            converter.ConvertUTF8(reinterpret_cast<const uint8_t *>(text), len);
        } else if (utfEncoding == 16) {
            converter.ConvertUTF16(reinterpret_cast<const uint8_t *>(text), len);
        } else if (utfEncoding == 32) {
            converter.ConvertUTF32(reinterpret_cast<const uint8_t *>(text), len);
        } else {
            converter.ConvertCP437(reinterpret_cast<const uint8_t *>(text), len);
        }

        DrawUnicodeTextStringCpu(img, *fd, converter.GetString(), static_cast<int32_t>(col), static_cast<int32_t>(row), textColor, bgColor, state.printMode,
                                 state.blendEnabled, fd->uFontHeight);
    }

    void GraphicsContext::Cls(uint32_t color, int32_t method) {
        (void)method;
        if (Error::IsPending()) {
            return;
        }

        ImageState &state = GetImageState(m_writeHandle);
        if (state.mode == 0) {
            std::lock_guard<std::mutex> lock(m_textMutex);
            state.textBuffer.assign(static_cast<std::size_t>(state.textCols * state.textRows), TextCell{' ', state.textFg, state.textBg});
            state.cursorCol = 1;
            state.cursorRow = 1;
            state.textDirty = true;
        } else {
            Image &img = GetImage(m_writeHandle);
            if (img.data != nullptr) {
                if (IsPalettedMode(state.mode)) {
                    const uint8_t index = ResolveColorIndex(color, state.palette);
                    std::memset(img.data, index, static_cast<std::size_t>(QBX::GetPixelDataSize(img.width, img.height, img.format)));
                } else if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    const std::size_t pixelCount = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
                    const uint32_t fillColor = BgraColorToValue(GetQbcColor(color));
                    std::fill(static_cast<uint32_t *>(img.data), static_cast<uint32_t *>(img.data) + pixelCount, fillColor);
                }
            }
        }
    }

    uint32_t GraphicsContext::BackgroundColor(int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const ImageState &state = GetImageState(target);
        return state.backgroundColor;
    }

    uint32_t GraphicsContext::ForegroundColor(int64_t handle) const {
        if (Error::IsPending()) {
            return 0;
        }
        const int64_t target = (handle == -1) ? m_writeHandle : handle;
        const ImageState &state = GetImageState(target);
        return state.foregroundColor;
    }

    int64_t GraphicsContext::CursorCol() const {
        const ImageState &state = GetImageState(m_writeHandle);
        return state.cursorCol;
    }

    int64_t GraphicsContext::CursorRow() const {
        const ImageState &state = GetImageState(m_writeHandle);
        return state.cursorRow;
    }

    int64_t GraphicsContext::FontWidth(int64_t fontHandle) {
        int64_t handle = (fontHandle < 0) ? GetImageState(m_writeHandle).fontHandle : fontHandle;
        const FontData *fd = GetFontData(handle);
        return (fd != nullptr) ? fd->fontWidth : 0;
    }

    int64_t GraphicsContext::FontHeight(int64_t fontHandle) {
        int64_t handle = (fontHandle < 0) ? GetImageState(m_writeHandle).fontHandle : fontHandle;
        const FontData *fd = GetFontData(handle);
        return (fd != nullptr) ? fd->charHeight : 0;
    }

    int64_t GraphicsContext::UFontHeight(int64_t fontHandle) {
        int64_t handle = (fontHandle < 0) ? GetImageState(m_writeHandle).fontHandle : fontHandle;
        const FontData *fd = GetFontData(handle);
        return (fd != nullptr) ? fd->uFontHeight : 0;
    }

    int64_t GraphicsContext::ULineSpacing(int64_t fontHandle) {
        int64_t handle = (fontHandle < 0) ? GetImageState(m_writeHandle).fontHandle : fontHandle;
        const FontData *fd = GetFontData(handle);
        return (fd != nullptr) ? fd->lineSpacing : 0;
    }

    int64_t GraphicsContext::PrintWidth(const char *text, int64_t imageHandle) {
        if (!text) {
            return 0;
        }
        int64_t handle = (imageHandle == -1) ? m_writeHandle : imageHandle;
        const ImageState &state = GetImageState(handle);
        const FontData *fd = GetFontData(state.fontHandle);
        if (fd == nullptr || !fd->loaded) {
            fd = &m_font16;
        }
        return MeasureText(*fd, text);
    }

    int64_t GraphicsContext::UPrintWidth(const char *text, int32_t utfEncoding, int64_t fontHandle) {
        if (!text) {
            return 0;
        }
        int64_t handle = (fontHandle < 0) ? GetImageState(m_writeHandle).fontHandle : fontHandle;
        const FontData *fd = GetFontData(handle);
        if (fd == nullptr || !fd->loaded) {
            fd = &m_font16;
        }
        QBX::Unicode::UTF32Converter converter;
        size_t len = std::strlen(text);
        if (utfEncoding == 8) {
            converter.ConvertUTF8(reinterpret_cast<const uint8_t *>(text), len);
        } else if (utfEncoding == 16) {
            converter.ConvertUTF16(reinterpret_cast<const uint8_t *>(text), len);
        } else if (utfEncoding == 32) {
            converter.ConvertUTF32(reinterpret_cast<const uint8_t *>(text), len);
        } else {
            converter.ConvertCP437(reinterpret_cast<const uint8_t *>(text), len);
        }
        return MeasureUnicodeText(*fd, converter.GetString());
    }

    int64_t GraphicsContext::UCharPos(const char *text, void *outArray, int64_t outArraySize, int32_t encoding, int64_t fontHandle) {
        if (!text) {
            return 0;
        }

        int64_t handle = (fontHandle < 0) ? GetImageState(m_writeHandle).fontHandle : fontHandle;
        const FontData *fd = GetFontData(handle);
        if (fd == nullptr || !fd->loaded) {
            fd = &m_font16;
        }

        float total = 0.0f;
        int32_t prev = -1;
        stbtt_fontinfo info{};
        bool infoValid = false;
        float scale = 0.0f;
        if (!fd->monospace && !fd->ttfData.empty()) {
            infoValid = stbtt_InitFont(&info, fd->ttfData.data(), 0) != 0;
            if (infoValid) {
                scale = stbtt_ScaleForMappingEmToPixels(&info, static_cast<float>(fd->baseSize));
            }
        }

        int32_t *out = static_cast<int32_t *>(outArray);
        int64_t maxPositions = outArraySize / sizeof(int32_t);
        int64_t codepoints = 0;

        QBX::Unicode::UTF32Converter converter;
        size_t len = std::strlen(text);
        if (encoding == 8) {
            converter.ConvertUTF8(reinterpret_cast<const uint8_t *>(text), len);
        } else if (encoding == 16) {
            converter.ConvertUTF16(reinterpret_cast<const uint8_t *>(text), len);
        } else if (encoding == 32) {
            converter.ConvertUTF32(reinterpret_cast<const uint8_t *>(text), len);
        } else {
            converter.ConvertCP437(reinterpret_cast<const uint8_t *>(text), len);
        }

        const std::u32string &u32str = converter.GetString();

        for (char32_t ch : u32str) {
            if (out && codepoints < maxPositions) {
                out[codepoints] = static_cast<int32_t>(std::lround(total));
            }
            codepoints++;

            const GraphicsContext::CachedGlyph *cg = GetOrCacheUnicodeGlyph(*fd, ch);
            if (cg) {
                float advance = cg->advanceX;
                if (prev != -1 && infoValid) {
                    const int kern = stbtt_GetCodepointKernAdvance(&info, prev, static_cast<int>(ch));
                    advance += kern * scale;
                }
                total += static_cast<float>(std::lround(advance));
            } else {
                int32_t mappedCh = '?';
                for (int32_t i = 0; i < 256; i++) {
                    if (QBX::Graphics::GetUnicodeForAscii(static_cast<uint8_t>(i)) == static_cast<uint32_t>(ch)) {
                        mappedCh = i;
                        break;
                    }
                }
                int32_t index = (mappedCh < fd->glyphCount) ? static_cast<int32_t>(mappedCh) : '?';
                if (index >= 0 && index < fd->glyphCount) {
                    total += static_cast<float>(std::lround(fd->font.glyphs[index].advanceX));
                }
            }
            prev = static_cast<int32_t>(ch);
        }

        // Write the final ending position
        if (out && codepoints < maxPositions) {
            out[codepoints] = static_cast<int32_t>(std::lround(total));
        }

        return codepoints;
    }

    void GraphicsContext::FreeImage(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }

        int64_t targetHandle = (handle == -2147483648LL) ? m_writeHandle : handle;
        if (targetHandle >= -1) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        const std::size_t index = ImageHandleToIndex(targetHandle);
        if (index >= m_images.size() || (m_images[index].data == nullptr && m_imageModes[index] != 0 && m_imageModes[index] != 33)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        if (m_imageConsole[index] != 0 || m_imageStates[index].isScreenPage) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        if (m_writeHandle == targetHandle) {
            m_writeHandle = m_displayHandle;
        }
        if (m_readHandle == targetHandle) {
            m_readHandle = m_displayHandle;
        }

        if (m_images[index].data != nullptr) {
            FreeImageData(m_images[index]);
        }
        if (index < m_palettedPresentImages.size() && m_palettedPresentImages[index].data != nullptr) {
            FreeImageData(m_palettedPresentImages[index]);
        }
        if (index < m_textures.size() && m_textures[index].id != 0) {
            const uint32_t texId = m_textures[index].id;
            MainLoop::RunOnMainThread([texId]() { Renderer::UnloadTexture(texId); });
        }
        if (index < m_renderTextures.size() && m_renderTextures[index].id != 0) {
            const RenderTexture2D rt = m_renderTextures[index];
            MainLoop::RunOnMainThread([rt]() { Renderer::UnloadRenderTexture({rt.id, rt.texture.id, rt.texture.width, rt.texture.height}); });
            m_renderTextures[index] = RenderTexture2D{};
        }
        ReleaseImageSlot(index);
    }

    int64_t GraphicsContext::NewImage(int64_t w, int64_t h, int32_t bpp) {
        if (w <= 0 || h <= 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        // _NEWIMAGE with a bpp of 0 creates a text-mode surface.
        if (bpp == 0) {
            const std::size_t index = CreateTextSurface(w, h);
            return ImageHandleFromIndex(index);
        }

        const std::size_t index = AcquireImageSlot();
        const int32_t mode = bpp;

        Image img;
        if (GraphicsContext::IsPalettedMode(mode)) {
            // Paletted modes store one byte per pixel (palette index).
            img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), PIXELFORMAT_UNCOMPRESSED_GRAYSCALE, 0);
        } else {
            img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), ColorBlack);
        }

        m_images[index] = img;
        m_textures[index] = Texture2D{};
        m_imageModes[index] = static_cast<int64_t>(mode);

        ImageState &state = m_imageStates[index];
        state = ImageState{};
        state.mode = mode;
        state.width = w;
        state.height = h;
        state.palette = GraphicsContext::DefaultPalette(mode);
        state.blendEnabled = (mode == 32 || mode == 33);

        // _NEWIMAGE with a bpp of 33 creates a hardware-accelerated surface.
        if (mode == 33) {
            if (m_renderTextures.size() <= index) {
                m_renderTextures.resize(m_images.size());
            }
            m_renderTextures[index] = MainLoop::RunOnMainThread([w, h]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(static_cast<int>(w), static_cast<int>(h));
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
        }

        return ImageHandleFromIndex(index);
    }

    int64_t GraphicsContext::NewImageFromRenderer(Image img, int64_t mode) {
        const std::size_t index = AcquireImageSlot();
        m_images[index] = img;
        m_textures[index] = Texture2D{};
        m_imageModes[index] = mode;

        ImageState &state = m_imageStates[index];
        state = ImageState{};
        state.mode = mode;
        state.width = img.width;
        state.height = img.height;

        // _LOADIMAGE with mode 33 creates a hardware-accelerated surface.
        if (mode == 33) {
            if (m_renderTextures.size() <= index) {
                m_renderTextures.resize(m_images.size());
            }
            m_renderTextures[index] = RenderTexture2D{};
            m_renderTextures[index] = MainLoop::RunOnMainThread([w = img.width, h = img.height]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(w, h);
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
            UploadImageToRenderTexture(ImageHandleFromIndex(index));
        }

        return ImageHandleFromIndex(index);
    }

    void GraphicsContext::EnsureHardwareLayerSize(int64_t handle, int64_t w, int64_t h) {
        if (w <= 0 || h <= 0) {
            return;
        }
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || m_imageModes[index] != 33) {
            return;
        }
        if (m_images[index].data != nullptr && m_images[index].width == w && m_images[index].height == h) {
            if (!Renderer::SupportsRenderTextures() ||
                (m_renderTextures[index].id != 0 && m_renderTextures[index].texture.width == w && m_renderTextures[index].texture.height == h)) {
                return;
            }
        }

        if (m_images[index].data != nullptr) {
            FreeImageData(m_images[index]);
        }
        if (index < m_renderTextures.size() && m_renderTextures[index].id != 0) {
            const RenderTexture2D oldRt = m_renderTextures[index];
            MainLoop::RunOnMainThread([oldRt]() { Renderer::UnloadRenderTexture({oldRt.id, oldRt.texture.id, oldRt.texture.width, oldRt.texture.height}); });
            m_renderTextures[index] = RenderTexture2D{};
        }

        Image img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), ColorBlack);
        m_images[index] = img;

        if (m_renderTextures.size() <= index) {
            m_renderTextures.resize(m_images.size());
        }
        if (Renderer::SupportsRenderTextures()) {
            m_renderTextures[index] = MainLoop::RunOnMainThread([w, h]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(static_cast<int>(w), static_cast<int>(h));
                if (rt.id == 0) {
                    return RenderTexture2D{};
                }
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
        }

        ImageState &state = m_imageStates[index];
        state.width = w;
        state.height = h;
    }

    void GraphicsContext::UploadImageToRenderTexture(int64_t handle) {
        const std::size_t index = ImageHandleToIndex(handle);
        if (index >= m_images.size() || m_imageModes[index] != 33) {
            return;
        }
        if (m_renderTextures.size() <= index) {
            m_renderTextures.resize(m_images.size());
        }
        if (m_renderTextures[index].id == 0 || m_images[index].data == nullptr) {
            return;
        }
        MainLoop::RunOnMainThread([this, index]() {
            if (index < m_renderTextures.size() && m_renderTextures[index].id != 0 && m_images[index].data != nullptr) {
                const Image &img = m_images[index];
                Renderer::UpdateTexture(m_renderTextures[index].texture.id, 0, 0, img.width, img.height, img.data, img.format);
            }
        });
    }

    int64_t GraphicsContext::CopyImage(int64_t sourceHandle, int32_t mode) {
        if (mode != 32 && mode != 33) {
            mode = 32;
        }

        // Handle the special "copy from the last hardware surface" handle.
        if (sourceHandle == 1) {
            if (m_hardwareLayerHandle != 0) {
                sourceHandle = m_hardwareLayerHandle;
            } else {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return 0;
            }
        }

        if (sourceHandle == 0) {
            sourceHandle = m_writeHandle;
        }

        if (sourceHandle == 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        const std::size_t srcIndex = ImageHandleToIndex(sourceHandle);
        if (srcIndex >= m_images.size() || (m_images[srcIndex].data == nullptr && m_imageModes[srcIndex] != 0 && m_imageModes[srcIndex] != 33)) {
            Error::Raise(Error::Code::InvalidHandle);
            return 0;
        }

        int64_t w = GetWidth(sourceHandle);
        int64_t h = GetHeight(sourceHandle);
        if (w <= 0 || h <= 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }

        const std::size_t dstIndex = AcquireImageSlot();
        m_imageModes[dstIndex] = static_cast<int64_t>(mode);
        m_imageStates[dstIndex] = ImageState{};
        m_imageStates[dstIndex].mode = mode;
        m_imageStates[dstIndex].width = w;
        m_imageStates[dstIndex].height = h;
        m_imageStates[dstIndex].printMode = m_imageStates[srcIndex].printMode;

        Image img = CreateImage(static_cast<int32_t>(w), static_cast<int32_t>(h), ColorBlack);

        if (m_images[srcIndex].data != nullptr && m_images[srcIndex].width == img.width && m_images[srcIndex].height == img.height) {
            const Image &src = m_images[srcIndex];
            const ImageState &srcState = m_imageStates[srcIndex];
            const std::size_t count = static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height);
            if (src.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
                uint8_t *dstPixels = static_cast<uint8_t *>(img.data);
                for (std::size_t i = 0; i < count; ++i) {
                    const uint8_t idx = srcPixels[i];
                    const uint32_t color = (idx < srcState.palette.size()) ? srcState.palette[idx] : PackColor(idx, idx, idx);
                    *reinterpret_cast<uint32_t *>(dstPixels + i * 4) = color;
                }
            } else {
                const std::size_t size = count * 4;
                std::memcpy(img.data, src.data, size);
            }
        }

        m_images[dstIndex] = img;
        m_textures[dstIndex] = Texture2D{};
        if (m_renderTextures.size() <= dstIndex) {
            m_renderTextures.resize(m_images.size());
        }
        m_renderTextures[dstIndex] = RenderTexture2D{};

        if (mode == 33) {
            m_renderTextures[dstIndex] = MainLoop::RunOnMainThread([w, h]() -> RenderTexture2D {
                Renderer::RenderTexture rt = Renderer::LoadRenderTexture(static_cast<int>(w), static_cast<int>(h));
                Renderer::BeginTextureMode(rt);
                Renderer::Clear(ColorTransparent);
                Renderer::EndTextureMode();
                return ToRenderTexture2D(rt);
            });
            UploadImageToRenderTexture(ImageHandleFromIndex(dstIndex));
        }

        return ImageHandleFromIndex(dstIndex);
    }

    void GraphicsContext::CopyImagePixels(std::size_t srcIndex, std::size_t dstIndex) {
        if (srcIndex >= m_images.size() || dstIndex >= m_images.size()) {
            return;
        }
        if (m_images[srcIndex].data == nullptr || m_images[dstIndex].data == nullptr) {
            return;
        }
        const Image &src = m_images[srcIndex];
        Image &dst = m_images[dstIndex];
        const std::size_t size = static_cast<std::size_t>(QBX::GetPixelDataSize(src.width, src.height, src.format));
        if (size > 0) {
            std::memcpy(dst.data, src.data, size);
        }
        m_imageStates[dstIndex].textDirty = true;
        if (dstIndex < m_textures.size() && m_textures[dstIndex].id != 0) {
            MainLoop::RunOnMainThread([this, dstIndex]() {
                if (dstIndex < m_textures.size() && m_textures[dstIndex].id != 0 && m_images[dstIndex].data != nullptr) {
                    const Image &img = m_images[dstIndex];
                    Renderer::UpdateTexture(m_textures[dstIndex].id, 0, 0, img.width, img.height, img.data, img.format);
                }
            });
        }
    }

    void GraphicsContext::CopyTextCells(std::size_t srcIndex, std::size_t dstIndex) {
        if (srcIndex >= m_imageStates.size() || dstIndex >= m_imageStates.size()) {
            return;
        }
        const ImageState &src = m_imageStates[srcIndex];
        ImageState &dst = m_imageStates[dstIndex];
        dst.textBuffer = src.textBuffer;
        dst.textCols = src.textCols;
        dst.textRows = src.textRows;
        dst.fontWidth = src.fontWidth;
        dst.fontHeight = src.fontHeight;
        dst.cursorCol = src.cursorCol;
        dst.cursorRow = src.cursorRow;
        dst.textFg = src.textFg;
        dst.textBg = src.textBg;
        dst.blinkEnabled = src.blinkEnabled;
        UpdateTextColors(dst);
        dst.textDirty = true;
    }

    bool GraphicsContext::StyleContains(const char *style, std::string_view option) const {
        if (style == nullptr || option.empty()) {
            return false;
        }

        const auto toLower = [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); };
        std::string s(style);
        std::string opt(option);
        std::transform(s.begin(), s.end(), s.begin(), toLower);
        std::transform(opt.begin(), opt.end(), opt.begin(), toLower);

        std::size_t pos = 0;
        while (pos < s.size()) {
            pos = s.find_first_not_of(", \t", pos);
            if (pos == std::string::npos) {
                break;
            }
            std::size_t end = s.find_first_of(", \t", pos);
            if (end == std::string::npos) {
                end = s.size();
            }
            if (s.compare(pos, end - pos, opt) == 0) {
                return true;
            }
            pos = end;
        }
        return false;
    }

    bool GraphicsContext::BuildFontFromTtf(FontData &bf, std::vector<uint8_t> data, int64_t size, const char *style) {
        if (data.empty() || size <= 0) {
            return false;
        }

        bf.ttfData = std::move(data);

        stbtt_fontinfo info;
        if (!stbtt_InitFont(&info, bf.ttfData.data(), 0)) {
            return false;
        }

        const float fontSize = static_cast<float>(size);
        const float scale = stbtt_ScaleForMappingEmToPixels(&info, fontSize);

        int ascent = 0;
        int descent = 0;
        int lineGap = 0;
        stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);

        constexpr int32_t firstCodepoint = 32;
        constexpr int32_t asciiChars = 95;
        constexpr int32_t numChars = 224; // 32..255 (printable ASCII + Latin-1)
        int32_t atlasW = 512;
        int32_t atlasH = 512;

        std::vector<uint8_t> bitmap;
        std::vector<stbtt_packedchar> packed(static_cast<std::size_t>(numChars));
        bool packedOk = false;

        for (int32_t dim = 512; dim <= 4096; dim *= 2) {
            atlasW = dim;
            atlasH = dim;
            bitmap.assign(static_cast<std::size_t>(atlasW) * atlasH, 0);

            stbtt_pack_context pc;
            if (!stbtt_PackBegin(&pc, bitmap.data(), atlasW, atlasH, 0, 1, nullptr)) {
                continue;
            }
            stbtt_PackSetOversampling(&pc, 1, 1);

            stbtt_pack_range range{};
            range.font_size = -fontSize;
            range.first_unicode_codepoint_in_range = firstCodepoint;
            range.array_of_unicode_codepoints = nullptr;
            range.num_chars = numChars;
            range.chardata_for_range = packed.data();

            if (stbtt_PackFontRanges(&pc, bf.ttfData.data(), 0, &range, 1)) {
                stbtt_PackEnd(&pc);
                packedOk = true;
                break;
            }
            stbtt_PackEnd(&pc);
        }

        if (!packedOk) {
            return false;
        }

        Image atlas = CreateImage(atlasW, atlasH, ColorTransparent);
        for (int32_t y = 0; y < atlasH; ++y) {
            for (int32_t x = 0; x < atlasW; ++x) {
                const uint8_t a = bitmap[static_cast<std::size_t>(y) * atlasW + x];
                if (a != 0) {
                    DrawPixel(atlas, x, y, Color{0xFF, 0xFF, 0xFF, a}, false);
                }
            }
        }

        bf.atlas = atlas;
        if (m_rendererInitialized) {
            bf.font.texture.id = Renderer::LoadTextureFromImage(ToRendererImage(atlas));
        } else {
            bf.font.texture.id = 0;
        }
        bf.font.texture.width = atlas.width;
        bf.font.texture.height = atlas.height;
        bf.font.texture.mipmaps = 1;
        bf.font.texture.format = atlas.format;

        int unitsPerEm = 0;
        stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
        if (info.head != 0) {
            // head table offset 18 stores uint16 unitsPerEm (big-endian)
            const uint8_t *headPtr = info.data + info.head;
            unitsPerEm = (static_cast<int>(headPtr[18]) << 8) | static_cast<int>(headPtr[19]);
        }
        const int32_t uAscentPix =
            (unitsPerEm > 0) ? static_cast<int32_t>((static_cast<int64_t>(ascent) * size) / unitsPerEm) : static_cast<int32_t>(ascent * scale);
        const int32_t legacyBaselinePix =
            (ascent - descent != 0)
                ? static_cast<int32_t>(std::lround((static_cast<double>(ascent) * static_cast<double>(fontSize)) / static_cast<double>(ascent - descent)))
                : uAscentPix;
        const int32_t uHeight = static_cast<int32_t>(std::lround((ascent - descent) * scale));
        const int32_t lineSpacingPix = static_cast<int32_t>(std::lround((ascent - descent + lineGap) * scale));

        bf.baseSize = static_cast<int32_t>(size);
        bf.charHeight = static_cast<int32_t>(size);
        bf.uFontHeight = uHeight;
        bf.lineSpacing = lineSpacingPix;
        bf.ascent = legacyBaselinePix;
        bf.uAscent = uAscentPix;
        bf.glyphCount = 256;
        bf.glyphStorage = std::make_unique<GlyphInfo[]>(256);
        bf.recStorage = std::make_unique<Rectangle[]>(256);
        bf.font.glyphs = bf.glyphStorage.get();
        bf.font.recs = bf.recStorage.get();
        bf.font.baseSize = static_cast<int32_t>(size);
        bf.font.glyphCount = 256;
        bf.font.glyphPadding = 0;

        float minAdvance = std::numeric_limits<float>::max();
        float maxAdvance = 0.0f;
        for (int32_t i = 0; i < asciiChars; ++i) {
            const float xadv = packed[static_cast<std::size_t>(i)].xadvance;
            minAdvance = std::min(minAdvance, xadv);
            maxAdvance = std::max(maxAdvance, xadv);
        }

        const int32_t maxAdvanceI = static_cast<int32_t>(std::lround(maxAdvance));
        const int32_t minAdvanceI = static_cast<int32_t>(std::lround(minAdvance));

        const bool forceMonospace = StyleContains(style, "monospace");
        const bool autoMono = StyleContains(style, "automono");
        const bool isMonospace = forceMonospace || (autoMono && std::abs(maxAdvanceI - minAdvanceI) <= 1);

        int32_t cellWidth = maxAdvanceI;
        if (isMonospace) {
            int advW = 0;
            int lsbW = 0;
            stbtt_GetCodepointHMetrics(&info, 'W', &advW, &lsbW);
            int wx0 = 0, wy0 = 0, wx1 = 0, wy1 = 0;
            stbtt_GetCodepointBox(&info, 'W', &wx0, &wy0, &wx1, &wy1);
            const int32_t wAdv = static_cast<int32_t>(std::lround(static_cast<float>(advW) * scale));
            const int32_t wBmp =
                static_cast<int32_t>(std::lround(static_cast<float>(wx1) * scale)) - static_cast<int32_t>(std::lround(static_cast<float>(wx0) * scale));
            const int32_t wWidth = std::max(wAdv, wBmp);
            if (wWidth > 0) {
                cellWidth = wWidth;
            }
            bf.cellWidth = cellWidth;
            bf.fontWidth = cellWidth;
        } else {
            bf.cellWidth = maxAdvanceI;
            bf.fontWidth = 0;
        }
        bf.monospace = isMonospace;

        for (int32_t ch = 0; ch < 256; ++ch) {
            GlyphInfo &g = bf.font.glyphs[ch];
            Rectangle &r = bf.font.recs[ch];
            g.value = ch;

            if (ch >= firstCodepoint && ch < firstCodepoint + numChars) {
                const stbtt_packedchar &p = packed[static_cast<std::size_t>(ch - firstCodepoint)];
                const int32_t gw = static_cast<int32_t>(p.x1) - static_cast<int32_t>(p.x0);
                const int32_t gh = static_cast<int32_t>(p.y1) - static_cast<int32_t>(p.y0);
                r.x = static_cast<float>(p.x0);
                r.y = static_cast<float>(p.y0);
                r.width = static_cast<float>(gw);
                r.height = static_cast<float>(gh);
                g.offsetX = static_cast<int32_t>(std::lround(p.xoff));
                g.offsetY = static_cast<int32_t>(std::lround(p.yoff));

                if (isMonospace) {
                    const int32_t glyphAdvI = static_cast<int32_t>(std::lround(p.xadvance));
                    g.offsetX = static_cast<int32_t>(std::lround(p.xoff)) + (cellWidth / 2) - (glyphAdvI / 2);
                    g.advanceX = static_cast<float>(cellWidth);
                } else {
                    g.advanceX = p.xadvance;
                }
            } else {
                r.x = 0.0f;
                r.y = 0.0f;
                r.width = 0.0f;
                r.height = 0.0f;
                g.offsetX = 0;
                g.offsetY = 0;
                g.advanceX = isMonospace ? static_cast<float>(cellWidth) : 0.0f;
            }
        }

        bf.loaded = true;
        return true;
    }

    int64_t GraphicsContext::LoadFont(const DString &source, int64_t size, const char *style) {
        if (Error::IsPending()) {
            return 0;
        }

        std::string styleString(style ? style : "");
        const auto run = [&, this]() -> int64_t {
            if (Error::IsPending()) {
                return 0;
            }

            const bool fromMemory = StyleContains(styleString.c_str(), "memory");
            std::vector<uint8_t> data;
            if (fromMemory) {
                data.assign(reinterpret_cast<const uint8_t *>(source.Data()), reinterpret_cast<const uint8_t *>(source.Data()) + source.Length());
            } else {
                const std::string_view path(source.Data(), static_cast<std::size_t>(source.Length()));
                const DString contents = FileSystem::ReadFile(path);
                if (contents.Length() > 0) {
                    data.assign(reinterpret_cast<const uint8_t *>(contents.Data()), reinterpret_cast<const uint8_t *>(contents.Data()) + contents.Length());
                }
            }

            if (data.empty()) {
                return 0;
            }
            if (size <= 0) {
                size = 16;
            }

            const int64_t handle = m_nextFontHandle++;
            auto &entry = m_loadedFonts[handle];
            entry = std::make_unique<FontData>();
            if (!BuildFontFromTtf(*entry, std::move(data), size, styleString.c_str())) {
                m_loadedFonts.erase(handle);
                return 0;
            }
            return handle;
        };

        if (!MainLoop::IsMainThread()) {
            return MainLoop::RunOnMainThread(run);
        }
        return run();
    }

    void GraphicsContext::FreeFont(int64_t handle) {
        if (Error::IsPending()) {
            return;
        }
        if (handle == 8 || handle == 9 || handle == 14 || handle == 15 || handle == 16 || handle == 17) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        const auto run = [&, this]() {
            auto it = m_loadedFonts.find(handle);
            if (it == m_loadedFonts.end()) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }

            for (const auto &state : m_imageStates) {
                if (state.fontHandle == handle) {
                    Error::Raise(Error::Code::IllegalFunctionCall);
                    return;
                }
            }

            FreeFontData(*it->second);
            m_loadedFonts.erase(it);
        };

        if (!MainLoop::IsMainThread()) {
            MainLoop::RunOnMainThread(run);
        } else {
            run();
        }
    }

    Image GraphicsContext::RenderTextSurface(int64_t handle, int32_t &outW, int32_t &outH) {
        outW = 0;
        outH = 0;
        std::lock_guard<std::mutex> lock(m_textMutex);
        const ImageState &state = GetImageState(handle);
        const FontData *fd = GetFontData(state.fontHandle);
        if (fd == nullptr || !fd->loaded) {
            fd = &m_font16;
        }

        int32_t cellW = static_cast<int32_t>(state.fontWidth);
        int32_t cellH = static_cast<int32_t>(state.fontHeight);
        if (cellW <= 0) {
            cellW = fd->cellWidth;
        }
        if (cellH <= 0) {
            cellH = fd->charHeight;
        }

        outW = static_cast<int32_t>(state.textCols) * cellW;
        outH = static_cast<int32_t>(state.textRows) * cellH;
        if (outW <= 0 || outH <= 0) {
            return Image{};
        }

        Image img = CreateImage(outW, outH, ColorTransparent);

        const auto effectiveFg = [](uint8_t fg) { return static_cast<uint8_t>(fg & 0x0F); };
        const auto effectiveBg = [&state](uint8_t fg, uint8_t bg) {
            return static_cast<uint8_t>((bg & 0x07) | (state.blinkEnabled ? 0 : ((fg & 0x10) ? 8 : 0)));
        };

        const Color defaultBg = GetTextColor(effectiveBg(state.textFg, state.textBg), state);
        const std::size_t pixelCount = static_cast<std::size_t>(outW) * outH;
        std::fill(static_cast<uint32_t *>(img.data), static_cast<uint32_t *>(img.data) + pixelCount, BgraColorToValue(defaultBg));

        for (int64_t row = 0; row < state.textRows; ++row) {
            for (int64_t col = 0; col < state.textCols; ++col) {
                const TextCell &cell = state.textBuffer[static_cast<std::size_t>(row * state.textCols + col)];
                const Color cellBg = GetTextColor(effectiveBg(cell.fg(), cell.bg()), state);
                const int32_t x = static_cast<int32_t>(col) * cellW;
                const int32_t y = static_cast<int32_t>(row) * cellH;
                if (cellBg.r != defaultBg.r || cellBg.g != defaultBg.g || cellBg.b != defaultBg.b || cellBg.a != defaultBg.a) {
                    for (int32_t py = y; py < y + cellH; ++py) {
                        for (int32_t px = x; px < x + cellW; ++px) {
                            DrawPixel(img, px, py, cellBg, false);
                        }
                    }
                }
                if (cell.ch() != ' ' && cell.ch() != 0) {
                    const Color fg = GetTextColor(effectiveFg(cell.fg()), state);
                    DrawTextCodepointCpu(img, *fd, nullptr, static_cast<int32_t>(cell.ch()), x, y + fd->ascent, fg, cellBg, 1, false);
                }
            }
        }

        return img;
    }

} // namespace QBX
