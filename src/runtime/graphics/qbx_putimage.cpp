// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace QBX {

    namespace {

        inline Color GetPixelColor(const Image &img, int32_t x, int32_t y, const std::vector<uint32_t> *palette) {
            if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const uint8_t idx = static_cast<const uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)];
                if (palette && idx < palette->size()) {
                    return ColorToBgra((*palette)[idx]);
                }
                return ColorToBgra(PackColor(idx, idx, idx));
            }
            const uint8_t *p =
                static_cast<const uint8_t *>(img.data) + (static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) + static_cast<std::size_t>(x)) * 4;
            return ColorToBgra(*reinterpret_cast<const uint32_t *>(p));
        }

        inline void SetPixelColor(Image &img, int32_t x, int32_t y, Color c, bool blend, const std::vector<uint32_t> *palette) {
            if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                const uint8_t idx = palette ? ResolveColorIndex(BgraColorToValue(c), *palette) : static_cast<uint8_t>(BgraColorToValue(c) & 0xFFu);
                static_cast<uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)] = idx;
                return;
            }
            uint8_t *p =
                static_cast<uint8_t *>(img.data) + (static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) + static_cast<std::size_t>(x)) * 4;
            if (!blend || c.a == 255) {
                *reinterpret_cast<uint32_t *>(p) = BgraColorToValue(c);
                return;
            }
            if (c.a == 0) {
                return;
            }
            Color dst = ColorToBgra(*reinterpret_cast<const uint32_t *>(p));
            *reinterpret_cast<uint32_t *>(p) = BgraColorToValue(AlphaBlend(dst, c));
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

        // Map a logical coordinate to a drawing-system (physical) coordinate using
        // the WINDOW and VIEW state of the given image.  This follows the same
        // pattern as PSet/Line: PMap handles WINDOW scaling, then the VIEW origin
        // is added when VIEW is used without SCREEN.
        float MapLogicalToPhysical(GraphicsContext &gc, int64_t handle, float coord, int32_t mode) {
            const GraphicsContext::ImageState &state = gc.GetImageState(handle);
            float result = coord;
            if (state.hasWindow) {
                result = gc.PMap(handle, coord, mode);
            }
            if (state.hasView && !state.viewScreen) {
                result += (mode == 0 || mode == 2) ? static_cast<float>(state.viewMinX) : static_cast<float>(state.viewMinY);
            }
            return result;
        }

        bool IsTextCellClear(const GraphicsContext::ImageState &state, int64_t col, int64_t row) {
            if (!state.clearColor.has_value()) {
                return false;
            }
            if (col < 0 || row < 0 || col >= state.textCols || row >= state.textRows) {
                return false;
            }
            const uint16_t value =
                state.textBuffer[static_cast<std::size_t>(row) * static_cast<std::size_t>(state.textCols) + static_cast<std::size_t>(col)].value;
            return value == static_cast<uint16_t>(state.clearColor.value() & 0xFFFFu);
        }

        bool IsGraphicsPixelClear(const GraphicsContext::ImageState &state, Color c) {
            if (!state.clearColor.has_value()) {
                return false;
            }
            return BgraColorToValue(c) == state.clearColor.value();
        }

    } // namespace

    void Graphics::PutImage(int64_t sourceHandle, int64_t destHandle, float dx1, float dy1, float dx2, float dy2, float sx1, float sy1, float sx2, float sy2,
                            uint32_t flags) {
        if (sourceHandle == 0) {
            sourceHandle = Graphics::GetSource();
        }
        if (destHandle == 0) {
            destHandle = Graphics::GetDest();
        }

        if (sourceHandle == 0 || destHandle == 0) {
            return;
        }

        GraphicsContext &gc = GraphicsContext::Instance();

        if (gc.IsHardwareImage(sourceHandle) && !gc.IsHardwareImage(destHandle)) {
            destHandle = (destHandle == 1) ? gc.Hardware1LayerHandle() : gc.HardwareLayerHandle();
            gc.EnsureHardwareLayerSize(destHandle, Graphics::GetWidth(Graphics::GetDest()), Graphics::GetHeight(Graphics::GetDest()));
        }

        const int64_t srcMode = gc.GetMode(sourceHandle);
        const int64_t dstMode = gc.GetMode(destHandle);

        if (srcMode != 0 && dstMode == 0) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        if (srcMode == 0 && dstMode != 0 && GraphicsContext::GetPaletteSize(dstMode) < 16) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        GraphicsContext::ImageState &srcState = gc.GetImageState(sourceHandle);
        GraphicsContext::ImageState &dstState = gc.GetImageState(destHandle);

        int32_t textW = 0;
        int32_t textH = 0;
        Image rendered;
        Image *src = nullptr;
        if (srcMode == 0) {
            rendered = gc.RenderTextSurface(sourceHandle, textW, textH);
            if (rendered.data != nullptr) {
                src = &rendered;
            }
        } else {
            src = &GraphicsInternal::GetImage(sourceHandle);
            if (src->data == nullptr) {
                return;
            }
        }

        const bool destCoordGiven = (flags & 1u) != 0;
        const bool destRectGiven = (flags & 2u) != 0;
        const bool sourceCoordGiven = (flags & 4u) != 0;
        const bool sourceRectGiven = (flags & 8u) != 0;
        const bool smooth = (flags & 16u) != 0;

        // Coordinates for _PUTIMAGE are interpreted in the coordinate system of the
        // destination handle being drawn to, just like other graphics statements.
        const int64_t coordContextHandle = destHandle;

        // Source and destination rectangles in physical coordinates.
        float sLeft = 0.0f;
        float sTop = 0.0f;
        float sRight = 0.0f;
        float sBottom = 0.0f;

        float dLeft = 0.0f;
        float dTop = 0.0f;
        float dRight = 0.0f;
        float dBottom = 0.0f;

        if (srcMode == 0) {
            // Text source: user coordinates are in text cells.
            const int32_t cellW = static_cast<int32_t>(srcState.fontWidth);
            const int32_t cellH = static_cast<int32_t>(srcState.fontHeight);
            const int32_t textCols = static_cast<int32_t>(srcState.textCols);
            const int32_t textRows = static_cast<int32_t>(srcState.textRows);

            float cellLeft = sourceCoordGiven ? sx1 : 0.0f;
            float cellTop = sourceCoordGiven ? sy1 : 0.0f;
            float cellRight = sourceRectGiven ? sx2 : static_cast<float>(textCols - 1);
            float cellBottom = sourceRectGiven ? sy2 : static_cast<float>(textRows - 1);

            if (cellRight < cellLeft) {
                std::swap(cellRight, cellLeft);
            }
            if (cellBottom < cellTop) {
                std::swap(cellBottom, cellTop);
            }

            sLeft = cellLeft * static_cast<float>(cellW);
            sTop = cellTop * static_cast<float>(cellH);
            sRight = (cellRight + 1.0f) * static_cast<float>(cellW) - 1.0f;
            sBottom = (cellBottom + 1.0f) * static_cast<float>(cellH) - 1.0f;
        } else {
            // When a source rectangle is omitted, copy from the full physical source
            // surface.  Explicit source coordinates are interpreted in the source
            // image's own WINDOW/VIEW coordinate system.
            sLeft = sourceCoordGiven ? MapLogicalToPhysical(gc, sourceHandle, sx1, 0) : 0.0f;
            sTop = sourceCoordGiven ? MapLogicalToPhysical(gc, sourceHandle, sy1, 1) : 0.0f;
            sRight = sourceRectGiven ? MapLogicalToPhysical(gc, sourceHandle, sx2, 0) : static_cast<float>(src->width - 1);
            sBottom = sourceRectGiven ? MapLogicalToPhysical(gc, sourceHandle, sy2, 1) : static_cast<float>(src->height - 1);
        }

        if (destCoordGiven) {
            dLeft = MapLogicalToPhysical(gc, coordContextHandle, dx1, 0);
            dTop = MapLogicalToPhysical(gc, coordContextHandle, dy1, 1);
            if (destRectGiven) {
                dRight = MapLogicalToPhysical(gc, coordContextHandle, dx2, 0);
                dBottom = MapLogicalToPhysical(gc, coordContextHandle, dy2, 1);
            } else {
                dRight = dLeft + (sRight - sLeft);
                dBottom = dTop + (sBottom - sTop);
            }
        } else {
            dLeft = 0.0f;
            dTop = 0.0f;
            if (dstMode == 0) {
                dRight = static_cast<float>(dstState.textCols - 1);
                dBottom = static_cast<float>(dstState.textRows - 1);
            } else {
                dRight = static_cast<float>(GraphicsInternal::GetImage(destHandle).width - 1);
                dBottom = static_cast<float>(GraphicsInternal::GetImage(destHandle).height - 1);
            }
        }

        if (srcMode == 0 && dstMode == 0) {
            // Text to text: cell copy with optional mirroring/flipping.
            const int64_t srcCols = srcState.textCols;
            const int64_t srcRows = srcState.textRows;
            const int64_t dstCols = dstState.textCols;
            const int64_t dstRows = dstState.textRows;

            const int64_t sLeftC = static_cast<int64_t>(sourceCoordGiven ? sx1 : 0.0f);
            const int64_t sTopC = static_cast<int64_t>(sourceCoordGiven ? sy1 : 0.0f);
            const int64_t sRightC = static_cast<int64_t>(sourceRectGiven ? sx2 : static_cast<float>(srcCols - 1));
            const int64_t sBottomC = static_cast<int64_t>(sourceRectGiven ? sy2 : static_cast<float>(srcRows - 1));

            int64_t dLeftC = static_cast<int64_t>(dx1);
            int64_t dTopC = static_cast<int64_t>(dy1);
            int64_t dRightC;
            int64_t dBottomC;
            if (destRectGiven) {
                dRightC = static_cast<int64_t>(dx2);
                dBottomC = static_cast<int64_t>(dy2);
            } else {
                dRightC = dLeftC + (sRightC - sLeftC);
                dBottomC = dTopC + (sBottomC - sTopC);
            }

            // Text-to-text does not support scaling.
            if (std::llabs(static_cast<long long>(dRightC - dLeftC)) != std::llabs(static_cast<long long>(sRightC - sLeftC)) ||
                std::llabs(static_cast<long long>(dBottomC - dTopC)) != std::llabs(static_cast<long long>(sBottomC - sTopC))) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }

            int64_t yStart = std::min(dTopC, dBottomC);
            int64_t yEnd = std::max(dTopC, dBottomC);
            int64_t xStart = std::min(dLeftC, dRightC);
            int64_t xEnd = std::max(dLeftC, dRightC);

            if (xStart < 0) {
                xStart = 0;
            }
            if (yStart < 0) {
                yStart = 0;
            }
            if (xEnd >= dstCols) {
                xEnd = dstCols - 1;
            }
            if (yEnd >= dstRows) {
                yEnd = dstRows - 1;
            }
            if (xStart > xEnd || yStart > yEnd) {
                return;
            }

            if (dstState.hasViewPrint) {
                const int64_t vpTop0 = dstState.viewPrintTop - 1;
                const int64_t vpBottom0 = dstState.viewPrintBottom - 1;
                if (yStart < vpTop0) {
                    yStart = vpTop0;
                }
                if (yEnd > vpBottom0) {
                    yEnd = vpBottom0;
                }
                if (yStart > yEnd) {
                    return;
                }
            }

            const float srcSpanX = static_cast<float>(sRightC - sLeftC);
            const float srcSpanY = static_cast<float>(sBottomC - sTopC);
            const float dstSpanX = static_cast<float>(dRightC - dLeftC);
            const float dstSpanY = static_cast<float>(dBottomC - dTopC);
            const float invDstSpanX = (dstSpanX != 0.0f) ? srcSpanX / dstSpanX : 0.0f;
            const float invDstSpanY = (dstSpanY != 0.0f) ? srcSpanY / dstSpanY : 0.0f;

            auto &dstBuffer = dstState.textBuffer;
            const auto &srcBuffer = srcState.textBuffer;

            for (int64_t dy = yStart; dy <= yEnd; ++dy) {
                const int64_t srcRow = static_cast<int64_t>(std::lround(static_cast<float>(sTopC) + static_cast<float>(dy - dTopC) * invDstSpanY));
                if (srcRow < 0 || srcRow >= srcRows) {
                    continue;
                }
                for (int64_t dx = xStart; dx <= xEnd; ++dx) {
                    const int64_t srcCol = static_cast<int64_t>(std::lround(static_cast<float>(sLeftC) + static_cast<float>(dx - dLeftC) * invDstSpanX));
                    if (srcCol < 0 || srcCol >= srcCols) {
                        continue;
                    }
                    const TextCell &srcCell =
                        srcBuffer[static_cast<std::size_t>(srcRow) * static_cast<std::size_t>(srcCols) + static_cast<std::size_t>(srcCol)];
                    if (srcState.clearColor.has_value() && srcCell.value == static_cast<uint16_t>(srcState.clearColor.value() & 0xFFFFu)) {
                        continue;
                    }
                    dstBuffer[static_cast<std::size_t>(dy) * static_cast<std::size_t>(dstCols) + static_cast<std::size_t>(dx)] = srcCell;
                }
            }

            dstState.textDirty = true;
            Graphics::SetCursor(static_cast<float>(dRightC), static_cast<float>(dBottomC));
            return;
        }

        // Remaining cases: text-to-graphics or graphics-to-graphics.
        if (src == nullptr || src->data == nullptr) {
            return;
        }

        if (srcMode == 0) {
            // Text-to-graphics does not support scaling.
            const float srcSpanW = std::abs(sRight - sLeft);
            const float srcSpanH = std::abs(sBottom - sTop);
            const float dstSpanW = std::abs(dRight - dLeft);
            const float dstSpanH = std::abs(dBottom - dTop);
            if (std::abs(dstSpanW - srcSpanW) > 1e-3f || std::abs(dstSpanH - srcSpanH) > 1e-3f) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
        }

        Image &dst = GraphicsInternal::GetImage(destHandle);
        if (dst.data == nullptr) {
            return;
        }

        const std::vector<uint32_t> *srcPalette = src->format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE ? &srcState.palette : nullptr;
        const std::vector<uint32_t> *dstPalette = dst.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE ? &dstState.palette : nullptr;
        const bool blend = dstState.blendEnabled && (srcMode == 0 || srcPalette || srcState.blendEnabled);

        const int32_t dw = dst.width;
        const int32_t dh = dst.height;
        const int32_t sw = src->width;
        const int32_t sh = src->height;

        // Fast path for identical full-image copies.
        if (!destCoordGiven && !sourceCoordGiven && !smooth && !srcState.clearColor.has_value() && dLeft == 0.0f && dTop == 0.0f &&
            dRight == static_cast<float>(dw - 1) && dBottom == static_cast<float>(dh - 1) && sLeft == 0.0f && sTop == 0.0f &&
            sRight == static_cast<float>(sw - 1) && sBottom == static_cast<float>(sh - 1) && dw == sw && dh == sh) {
            const std::size_t count = static_cast<std::size_t>(sw) * static_cast<std::size_t>(sh);
            if (src->format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE && dst.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                std::memcpy(dst.data, src->data, count);
            } else if (src->format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                uint8_t *dstPixels = static_cast<uint8_t *>(dst.data);
                const uint8_t *srcPixels = static_cast<const uint8_t *>(src->data);
                for (std::size_t i = 0; i < count; ++i) {
                    const uint8_t idx = srcPixels[i];
                    Color c = (srcPalette && idx < srcPalette->size()) ? ColorToBgra((*srcPalette)[idx]) : ColorToBgra(PackColor(idx, idx, idx));
                    *reinterpret_cast<uint32_t *>(dstPixels + i * 4) = BgraColorToValue(c);
                }
            } else if (dst.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                uint8_t *dstPixels = static_cast<uint8_t *>(dst.data);
                const uint8_t *srcPixels = static_cast<const uint8_t *>(src->data);
                for (std::size_t i = 0; i < count; ++i) {
                    const Color c = ColorToBgra(*reinterpret_cast<const uint32_t *>(srcPixels + i * 4));
                    dstPixels[i] = dstPalette ? ResolveColorIndex(BgraColorToValue(c), *dstPalette) : static_cast<uint8_t>(BgraColorToValue(c) & 0xFFu);
                }
            } else if (blend && srcMode != 0) {
                auto *dstPixels = static_cast<uint32_t *>(dst.data);
                const auto *srcPixels = static_cast<const uint32_t *>(src->data);
                for (std::size_t i = 0; i < count; ++i) {
                    dstPixels[i] = BgraColorToValue(AlphaBlend(ColorToBgra(dstPixels[i]), ColorToBgra(srcPixels[i])));
                }
            } else {
                const std::size_t size = count * 4;
                std::memcpy(dst.data, src->data, size);
            }
            Graphics::SetCursor(dRight, dBottom);
            if (gc.IsHardwareImage(destHandle)) {
                gc.UploadImageToRenderTexture(destHandle);
            }
            return;
        }

        // Determine the drawing-system bounds for the destination loop.
        int32_t yStart = static_cast<int32_t>(std::floor(std::min(dTop, dBottom)));
        int32_t yEnd = static_cast<int32_t>(std::floor(std::max(dTop, dBottom)));
        int32_t xStart = static_cast<int32_t>(std::floor(std::min(dLeft, dRight)));
        int32_t xEnd = static_cast<int32_t>(std::floor(std::max(dLeft, dRight)));

        if (dstState.hasView) {
            xStart = std::max(xStart, dstState.viewMinX);
            yStart = std::max(yStart, dstState.viewMinY);
            xEnd = std::min(xEnd, dstState.viewMaxX);
            yEnd = std::min(yEnd, dstState.viewMaxY);
        }

        xStart = std::max(xStart, 0);
        yStart = std::max(yStart, 0);
        xEnd = std::min(xEnd, dw - 1);
        yEnd = std::min(yEnd, dh - 1);

        if (xStart > xEnd || yStart > yEnd) {
            Graphics::SetCursor(dRight, dBottom);
            if (gc.IsHardwareImage(destHandle)) {
                gc.UploadImageToRenderTexture(destHandle);
            }
            return;
        }

        const float destW = dRight - dLeft;
        const float destH = dBottom - dTop;
        const float srcW = sRight - sLeft;
        const float srcH = sBottom - sTop;

        if (std::abs(destW) < 1e-6f || std::abs(destH) < 1e-6f || std::abs(srcW) < 1e-6f || std::abs(srcH) < 1e-6f) {
            Graphics::SetCursor(dRight, dBottom);
            if (gc.IsHardwareImage(destHandle)) {
                gc.UploadImageToRenderTexture(destHandle);
            }
            return;
        }

        const float invSrcW = srcW / destW;
        const float invSrcH = srcH / destH;

        const int32_t cellW = (srcMode == 0) ? static_cast<int32_t>(srcState.fontWidth) : 1;
        const int32_t cellH = (srcMode == 0) ? static_cast<int32_t>(srcState.fontHeight) : 1;

        for (int32_t y = yStart; y <= yEnd; ++y) {
            const float sv = sTop + (static_cast<float>(y) - dTop) * invSrcH;
            for (int32_t x = xStart; x <= xEnd; ++x) {
                const float su = sLeft + (static_cast<float>(x) - dLeft) * invSrcW;

                if (srcState.hasView) {
                    if (su < static_cast<float>(srcState.viewMinX) || su > static_cast<float>(srcState.viewMaxX) ||
                        sv < static_cast<float>(srcState.viewMinY) || sv > static_cast<float>(srcState.viewMaxY)) {
                        continue;
                    }
                }

                Color col;
                if (smooth) {
                    if (su < 0.0f || sv < 0.0f || su >= static_cast<float>(sw) || sv >= static_cast<float>(sh)) {
                        continue;
                    }
                    col = SampleBilinear(*src, su, sv, srcPalette);
                } else {
                    const int32_t ix = static_cast<int32_t>(std::floor(su + 0.5f));
                    const int32_t iy = static_cast<int32_t>(std::floor(sv + 0.5f));
                    if (ix < 0 || iy < 0 || ix >= sw || iy >= sh) {
                        continue;
                    }
                    col = GetPixelColor(*src, ix, iy, srcPalette);
                }

                if (srcMode == 0) {
                    const int64_t srcCol = static_cast<int64_t>(std::floor(su / static_cast<float>(cellW)));
                    const int64_t srcRow = static_cast<int64_t>(std::floor(sv / static_cast<float>(cellH)));
                    if (IsTextCellClear(srcState, srcCol, srcRow)) {
                        continue;
                    }
                } else {
                    if (IsGraphicsPixelClear(srcState, col)) {
                        continue;
                    }
                }

                if (blend && col.a == 0) {
                    continue;
                }

                SetPixelColor(dst, x, y, col, blend, dstPalette);
            }
        }

        Graphics::SetCursor(dRight, dBottom);

        if (gc.IsHardwareImage(destHandle)) {
            gc.UploadImageToRenderTexture(destHandle);
        }
    }

} // namespace QBX
