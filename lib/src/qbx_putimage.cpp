#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace QBX {

    namespace {

        inline Color PixelToColor(uint32_t pixel) {
            return Color{
                static_cast<unsigned char>(pixel & 0xFFu),
                static_cast<unsigned char>((pixel >> 8) & 0xFFu),
                static_cast<unsigned char>((pixel >> 16) & 0xFFu),
                static_cast<unsigned char>((pixel >> 24) & 0xFFu),
            };
        }

        inline uint32_t ColorToPixel(Color c) {
            return static_cast<uint32_t>(c.r) |
                   (static_cast<uint32_t>(c.g) << 8) |
                   (static_cast<uint32_t>(c.b) << 16) |
                   (static_cast<uint32_t>(c.a) << 24);
        }

        inline Color GetPixelColor(const Image &img, int32_t x, int32_t y, const std::vector<uint32_t> *palette) {
            if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const uint8_t idx = static_cast<const uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)];
                if (palette && idx < palette->size()) {
                    return PixelToColor((*palette)[idx]);
                }
                const uint32_t v = 0xFF000000u | (static_cast<uint32_t>(idx) << 16) | (static_cast<uint32_t>(idx) << 8) | static_cast<uint32_t>(idx);
                return PixelToColor(v);
            }
            const uint8_t *p = static_cast<const uint8_t *>(img.data) +
                               (static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) + static_cast<std::size_t>(x)) * 4;
            return PixelToColor(*reinterpret_cast<const uint32_t *>(p));
        }

        inline void SetPixelColor(Image &img, int32_t x, int32_t y, Color c, bool blend, const std::vector<uint32_t> *palette) {
            if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const uint8_t idx = palette ? ResolveColorIndex(ColorToPixel(c), *palette) : static_cast<uint8_t>(ColorToPixel(c) & 0xFFu);
                static_cast<uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)] = idx;
                return;
            }
            uint8_t *p = static_cast<uint8_t *>(img.data) +
                         (static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) + static_cast<std::size_t>(x)) * 4;
            if (!blend || c.a == 255) {
                *reinterpret_cast<uint32_t *>(p) = ColorToPixel(c);
                return;
            }
            if (c.a == 0) {
                return;
            }
            Color dst = PixelToColor(*reinterpret_cast<const uint32_t *>(p));
            *reinterpret_cast<uint32_t *>(p) = ColorToPixel(ColorAlphaBlend(dst, c, WHITE));
        }

        inline Color SampleBilinear(const Image &img, float u, float v, const std::vector<uint32_t> *palette) {
            const int32_t w = img.width;
            const int32_t h = img.height;

            const float fx = std::floor(u);
            const float fy = std::floor(v);
            int32_t x0 = static_cast<int32_t>(fx);
            int32_t y0 = static_cast<int32_t>(fy);
            int32_t x1 = x0 + 1;
            int32_t y1 = y0 + 1;

            if (x0 < 0 || y0 < 0 || x0 >= w || y0 >= h) {
                return Color{0, 0, 0, 0};
            }

            x1 = std::min(x1, w - 1);
            y1 = std::min(y1, h - 1);

            const float dx = u - fx;
            const float dy = v - fy;

            Color c00 = GetPixelColor(img, x0, y0, palette);
            Color c10 = GetPixelColor(img, x1, y0, palette);
            Color c01 = GetPixelColor(img, x0, y1, palette);
            Color c11 = GetPixelColor(img, x1, y1, palette);

            Color top = ColorLerp(c00, c10, dx);
            Color bottom = ColorLerp(c01, c11, dx);
            return ColorLerp(top, bottom, dy);
        }

    } // namespace

    void Graphics::PutImage(int64_t sourceHandle, int64_t destHandle,
                            float dx1, float dy1, float dx2, float dy2,
                            float sx1, float sy1, float sx2, float sy2,
                            uint32_t flags) {
        if (sourceHandle == 0) {
            sourceHandle = Graphics::GetSource();
        }
        if (destHandle == 0) {
            destHandle = Graphics::GetDest();
        }

        if (GraphicsContext::Instance().IsHardwareImage(sourceHandle) && !GraphicsContext::Instance().IsHardwareImage(destHandle)) {
            destHandle = GraphicsContext::Instance().HardwareLayerHandle();
            GraphicsContext::Instance().EnsureHardwareLayerSize(destHandle, Graphics::GetWidth(Graphics::GetDest()), Graphics::GetHeight(Graphics::GetDest()));
        }

        Image &dst = GraphicsInternal::GetImage(destHandle);
        Image &src = GraphicsInternal::GetImage(sourceHandle);
        if (dst.data == nullptr || src.data == nullptr) {
            return;
        }

        const GraphicsContext::ImageState &srcState = GraphicsContext::Instance().GetImageState(sourceHandle);
        const GraphicsContext::ImageState &dstState = GraphicsContext::Instance().GetImageState(destHandle);
        const std::vector<uint32_t> *srcPalette = src.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE ? &srcState.palette : nullptr;
        const std::vector<uint32_t> *dstPalette = dst.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE ? &dstState.palette : nullptr;

        const int32_t dw = dst.width;
        const int32_t dh = dst.height;
        const int32_t sw = src.width;
        const int32_t sh = src.height;

        const bool destCoordGiven = (flags & 1u) != 0;
        const bool destRectGiven = (flags & 2u) != 0;
        const bool sourceCoordGiven = (flags & 4u) != 0;
        const bool sourceRectGiven = (flags & 8u) != 0;
        const bool smooth = (flags & 16u) != 0;

        float sLeft = sourceCoordGiven ? sx1 : 0.0f;
        float sTop = sourceCoordGiven ? sy1 : 0.0f;
        float sRight = sourceRectGiven ? sx2 : static_cast<float>(sw - 1);
        float sBottom = sourceRectGiven ? sy2 : static_cast<float>(sh - 1);

        float dLeft, dTop, dRight, dBottom;
        if (destCoordGiven) {
            dLeft = dx1;
            dTop = dy1;
            if (destRectGiven) {
                dRight = dx2;
                dBottom = dy2;
            } else {
                dRight = dLeft + (sRight - sLeft);
                dBottom = dTop + (sBottom - sTop);
            }
        } else {
            dLeft = 0.0f;
            dTop = 0.0f;
            dRight = static_cast<float>(dw - 1);
            dBottom = static_cast<float>(dh - 1);
        }

        const bool blend = dstState.blendEnabled;

        if (!destCoordGiven && !sourceCoordGiven && !smooth && !blend &&
            dLeft == 0.0f && dTop == 0.0f && dRight == static_cast<float>(dw - 1) && dBottom == static_cast<float>(dh - 1) &&
            sLeft == 0.0f && sTop == 0.0f && sRight == static_cast<float>(sw - 1) && sBottom == static_cast<float>(sh - 1) &&
            dw == sw && dh == sh) {
            const std::size_t count = static_cast<std::size_t>(sw) * static_cast<std::size_t>(sh);
            if (src.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE && dst.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                std::memcpy(dst.data, src.data, count);
            } else if (src.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                uint8_t *dstPixels = static_cast<uint8_t *>(dst.data);
                const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
                for (std::size_t i = 0; i < count; ++i) {
                    const uint8_t idx = srcPixels[i];
                    Color c = (srcPalette && idx < srcPalette->size()) ? PixelToColor((*srcPalette)[idx]) : PixelToColor(0xFF000000u | (static_cast<uint32_t>(idx) << 16) | (static_cast<uint32_t>(idx) << 8) | idx);
                    *reinterpret_cast<uint32_t *>(dstPixels + i * 4) = ColorToPixel(c);
                }
            } else if (dst.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                uint8_t *dstPixels = static_cast<uint8_t *>(dst.data);
                const uint8_t *srcPixels = static_cast<const uint8_t *>(src.data);
                for (std::size_t i = 0; i < count; ++i) {
                    const Color c = PixelToColor(*reinterpret_cast<const uint32_t *>(srcPixels + i * 4));
                    dstPixels[i] = dstPalette ? ResolveColorIndex(ColorToPixel(c), *dstPalette) : static_cast<uint8_t>(ColorToPixel(c) & 0xFFu);
                }
            } else {
                const std::size_t size = count * 4;
                std::memcpy(dst.data, src.data, size);
            }
            Graphics::SetCursor(dRight, dBottom);
            return;
        }

        int32_t xStart = static_cast<int32_t>(std::floor(std::min(dLeft, dRight)));
        int32_t xEnd = static_cast<int32_t>(std::floor(std::max(dLeft, dRight)));
        int32_t yStart = static_cast<int32_t>(std::floor(std::min(dTop, dBottom)));
        int32_t yEnd = static_cast<int32_t>(std::floor(std::max(dTop, dBottom)));

        if (xStart < 0) {
            xStart = 0;
        }
        if (yStart < 0) {
            yStart = 0;
        }
        if (xEnd >= dw) {
            xEnd = dw - 1;
        }
        if (yEnd >= dh) {
            yEnd = dh - 1;
        }
        if (xStart > xEnd || yStart > yEnd) {
            Graphics::SetCursor(dRight, dBottom);
            return;
        }

        const float destW = dRight - dLeft;
        const float destH = dBottom - dTop;
        const float srcW = sRight - sLeft;
        const float srcH = sBottom - sTop;

        if (std::abs(destW) < 1e-6f || std::abs(destH) < 1e-6f || std::abs(srcW) < 1e-6f || std::abs(srcH) < 1e-6f) {
            Graphics::SetCursor(dRight, dBottom);
            return;
        }

        const float srcLeft = sLeft;
        const float srcTop = sTop;
        const float invSrcW = srcW / destW;
        const float invSrcH = srcH / destH;

        for (int32_t y = yStart; y <= yEnd; ++y) {
            const float sv = srcTop + (static_cast<float>(y) - dTop) * invSrcH;
            for (int32_t x = xStart; x <= xEnd; ++x) {
                const float su = srcLeft + (static_cast<float>(x) - dLeft) * invSrcW;

                Color col;
                if (smooth) {
                    if (su < 0.0f || sv < 0.0f || su >= static_cast<float>(sw) || sv >= static_cast<float>(sh)) {
                        continue;
                    }
                    col = SampleBilinear(src, su, sv, srcPalette);
                } else {
                    const int32_t ix = static_cast<int32_t>(std::floor(su + 0.5f));
                    const int32_t iy = static_cast<int32_t>(std::floor(sv + 0.5f));
                    if (ix < 0 || iy < 0 || ix >= sw || iy >= sh) {
                        continue;
                    }
                    col = GetPixelColor(src, ix, iy, srcPalette);
                }

                if (blend && col.a == 0) {
                    continue;
                }

                SetPixelColor(dst, x, y, col, blend, dstPalette);
            }
        }

        Graphics::SetCursor(dRight, dBottom);

        if (GraphicsContext::Instance().IsHardwareImage(destHandle)) {
            GraphicsContext::Instance().UploadImageToRenderTexture(destHandle);
        }
    }

} // namespace QBX
