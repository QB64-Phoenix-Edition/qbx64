// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include <algorithm>

namespace QBX {

    namespace {

        void MapLineEndPoints(const GraphicsContext::ImageState &state, int64_t destHandle, float x1, float y1, float x2, float y2, float &ax1, float &ay1,
                              float &ax2, float &ay2) {
            if (state.hasWindow) {
                ax1 = GraphicsContext::Instance().PMap(destHandle, x1, 0);
                ay1 = GraphicsContext::Instance().PMap(destHandle, y1, 1);
                ax2 = GraphicsContext::Instance().PMap(destHandle, x2, 0);
                ay2 = GraphicsContext::Instance().PMap(destHandle, y2, 1);
            } else {
                ax1 = x1;
                ay1 = y1;
                ax2 = x2;
                ay2 = y2;
            }
            if (state.hasView && !state.viewScreen) {
                const float ox = static_cast<float>(state.viewMinX);
                const float oy = static_cast<float>(state.viewMinY);
                ax1 += ox;
                ay1 += oy;
                ax2 += ox;
                ay2 += oy;
            }
        }

        constexpr int32_t Inside = 0;
        constexpr int32_t Left = 1;
        constexpr int32_t Right = 2;
        constexpr int32_t Bottom = 4;
        constexpr int32_t Top = 8;

        int32_t ComputeOutCode(float x, float y, int32_t minX, int32_t minY, int32_t maxX, int32_t maxY) {
            int32_t code = Inside;
            if (x < minX)
                code |= Left;
            else if (x > maxX)
                code |= Right;
            if (y < minY)
                code |= Top; // screen y increases downward
            else if (y > maxY)
                code |= Bottom;
            return code;
        }

        bool CohenSutherlandClip(float &x1, float &y1, float &x2, float &y2, int32_t minX, int32_t minY, int32_t maxX, int32_t maxY) {
            int32_t outcode0 = ComputeOutCode(x1, y1, minX, minY, maxX, maxY);
            int32_t outcode1 = ComputeOutCode(x2, y2, minX, minY, maxX, maxY);
            while (true) {
                if ((outcode0 | outcode1) == 0) {
                    return true;
                }
                if ((outcode0 & outcode1) != 0) {
                    return false;
                }
                float x, y;
                int32_t outcodeOut = outcode0 ? outcode0 : outcode1;
                if (outcodeOut & Bottom) {
                    x = x1 + (x2 - x1) * (static_cast<float>(maxY) - y1) / (y2 - y1);
                    y = static_cast<float>(maxY);
                } else if (outcodeOut & Top) {
                    x = x1 + (x2 - x1) * (static_cast<float>(minY) - y1) / (y2 - y1);
                    y = static_cast<float>(minY);
                } else if (outcodeOut & Right) {
                    y = y1 + (y2 - y1) * (static_cast<float>(maxX) - x1) / (x2 - x1);
                    x = static_cast<float>(maxX);
                } else if (outcodeOut & Left) {
                    y = y1 + (y2 - y1) * (static_cast<float>(minX) - x1) / (x2 - x1);
                    x = static_cast<float>(minX);
                } else {
                    return false;
                }
                if (outcodeOut == outcode0) {
                    x1 = x;
                    y1 = y;
                    outcode0 = ComputeOutCode(x1, y1, minX, minY, maxX, maxY);
                } else {
                    x2 = x;
                    y2 = y;
                    outcode1 = ComputeOutCode(x2, y2, minX, minY, maxX, maxY);
                }
            }
        }

    } // namespace

    void Graphics::Line(float x1, float y1, float x2, float y2, std::optional<uint32_t> color, int32_t style, uint32_t pattern, int32_t flags) {
        SetCursor(x2, y2);
        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }
        const uint32_t c = color.has_value() ? color.value() : ForegroundColor();
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);

        float ax1, ay1, ax2, ay2;
        MapLineEndPoints(state, destHandle, x1, y1, x2, y2, ax1, ay1, ax2, ay2);

        const bool isBox = (flags & 1) != 0;
        const bool isBoxFilled = (flags & 2) != 0;
        const bool hasPattern = (style != 0) && !isBoxFilled;
        const uint16_t styleMask = hasPattern ? static_cast<uint16_t>(pattern & 0xFFFFu) : 0xFFFFu;

        // Clip segment endpoints for unboxed lines before Bresenham iteration;
        // box edges clip per-pixel against VIEW / image bounds so partial boxes keep exact geometry.
        if (!isBox && !isBoxFilled && state.hasView) {
            if (!CohenSutherlandClip(ax1, ay1, ax2, ay2, state.viewMinX, state.viewMinY, state.viewMaxX, state.viewMaxY)) {
                return;
            }
        }

        const int32_t ix1 = static_cast<int32_t>(std::lround(ax1));
        const int32_t iy1 = static_cast<int32_t>(std::lround(ay1));
        const int32_t ix2 = static_cast<int32_t>(std::lround(ax2));
        const int32_t iy2 = static_cast<int32_t>(std::lround(ay2));

        const bool isIndexed = (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE);
        const uint8_t index = isIndexed ? ResolveColorIndex(c, state.palette) : 0;
        const bool blend = isIndexed ? false : state.blendEnabled;
        const Color col = isIndexed ? Color{} : GetQbcColor(c);

        auto plotClipped = [&](int32_t px, int32_t py) {
            if (state.hasView && (px < state.viewMinX || px > state.viewMaxX || py < state.viewMinY || py > state.viewMaxY)) {
                return;
            }
            if (isIndexed) {
                DrawPixel(img, px, py, index);
            } else {
                DrawPixel(img, px, py, col, blend);
            }
        };

        auto drawStyledLine = [&](int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2) {
            int32_t dx = std::abs(sx2 - sx1);
            int32_t dy = std::abs(sy2 - sy1);
            int32_t sx = (sx1 < sx2) ? 1 : -1;
            int32_t sy = (sy1 < sy2) ? 1 : -1;
            int32_t err = dx - dy;
            int32_t step = 0;
            while (true) {
                if ((styleMask & (0x8000u >> (step & 15))) != 0) {
                    plotClipped(sx1, sy1);
                }
                if (sx1 == sx2 && sy1 == sy2) {
                    break;
                }
                const int32_t e2 = 2 * err;
                if (e2 > -dy) {
                    err -= dy;
                    sx1 += sx;
                }
                if (e2 < dx) {
                    err += dx;
                    sy1 += sy;
                }
                ++step;
            }
        };

        if (isBoxFilled) {
            const int32_t bx1 = std::min(ix1, ix2);
            const int32_t by1 = std::min(iy1, iy2);
            const int32_t bx2 = std::max(ix1, ix2);
            const int32_t by2 = std::max(iy1, iy2);
            if (!state.hasView) {
                const int32_t w = bx2 - bx1 + 1;
                const int32_t h = by2 - by1 + 1;
                if (isIndexed) {
                    DrawRectangle(img, bx1, by1, w, h, index);
                } else {
                    DrawRectangle(img, bx1, by1, w, h, col, blend);
                }
            } else {
                const int32_t startX = std::max(bx1, state.viewMinX);
                const int32_t endX = std::min(bx2, state.viewMaxX);
                const int32_t startY = std::max(by1, state.viewMinY);
                const int32_t endY = std::min(by2, state.viewMaxY);
                for (int32_t row = startY; row <= endY; ++row) {
                    for (int32_t px = startX; px <= endX; ++px) {
                        if (isIndexed) {
                            DrawPixel(img, px, row, index);
                        } else {
                            DrawPixel(img, px, row, col, blend);
                        }
                    }
                }
            }
        } else if (isBox) {
            if (!hasPattern && !state.hasView) {
                const int32_t bx = std::min(ix1, ix2);
                const int32_t by = std::min(iy1, iy2);
                const int32_t w = std::abs(ix2 - ix1) + 1;
                const int32_t h = std::abs(iy2 - iy1) + 1;
                if (isIndexed) {
                    DrawRectangleOutline(img, bx, by, w, h, index);
                } else {
                    DrawRectangleOutline(img, bx, by, w, h, col, blend);
                }
            } else {
                const int32_t bx1 = std::min(ix1, ix2);
                const int32_t by1 = std::min(iy1, iy2);
                const int32_t bx2 = std::max(ix1, ix2);
                const int32_t by2 = std::max(iy1, iy2);
                drawStyledLine(bx1, by1, bx2, by1);
                if (by2 > by1) {
                    drawStyledLine(bx1, by2, bx2, by2);
                }
                if (by2 > by1 + 1) {
                    drawStyledLine(bx1, by1 + 1, bx1, by2 - 1);
                    if (bx2 > bx1) {
                        drawStyledLine(bx2, by1 + 1, bx2, by2 - 1);
                    }
                }
            }
        } else {
            if (!hasPattern && !state.hasView) {
                if (isIndexed) {
                    DrawLine(img, ix1, iy1, ix2, iy2, index);
                } else {
                    DrawLine(img, ix1, iy1, ix2, iy2, col, blend);
                }
            } else {
                drawStyledLine(ix1, iy1, ix2, iy2);
            }
        }
    }

} // namespace QBX
