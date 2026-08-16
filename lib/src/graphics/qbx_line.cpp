#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include <algorithm>

namespace QBX {

    namespace {

        void MapLineEndPoints(const GraphicsContext::ImageState &state, int64_t destHandle,
                              float x1, float y1, float x2, float y2,
                              float &ax1, float &ay1, float &ax2, float &ay2) {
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
        constexpr int32_t Left   = 1;
        constexpr int32_t Right  = 2;
        constexpr int32_t Bottom = 4;
        constexpr int32_t Top    = 8;

        int32_t ComputeOutCode(float x, float y, int32_t minX, int32_t minY, int32_t maxX, int32_t maxY) {
            int32_t code = Inside;
            if (x < minX)      code |= Left;
            else if (x > maxX) code |= Right;
            if (y < minY)      code |= Top;     // screen y increases downward
            else if (y > maxY) code |= Bottom;
            return code;
        }

        bool CohenSutherlandClip(float &x1, float &y1, float &x2, float &y2,
                                 int32_t minX, int32_t minY, int32_t maxX, int32_t maxY) {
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
        (void)style;
        (void)pattern;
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

        if (state.hasView) {
            if (!CohenSutherlandClip(ax1, ay1, ax2, ay2,
                                     state.viewMinX, state.viewMinY, state.viewMaxX, state.viewMaxY)) {
                return;
            }
        }

        const int32_t ix1 = static_cast<int32_t>(std::lround(ax1));
        const int32_t iy1 = static_cast<int32_t>(std::lround(ay1));
        const int32_t ix2 = static_cast<int32_t>(std::lround(ax2));
        const int32_t iy2 = static_cast<int32_t>(std::lround(ay2));

        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            const uint8_t index = ResolveColorIndex(c, state.palette);
            if (flags & 2) { // BF
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangle(img, ix1, iy1, w, h, index);
            } else if (flags & 1) { // B
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangleOutline(img, ix1, iy1, w, h, index);
            } else {
                DrawLine(img, ix1, iy1, ix2, iy2, index);
            }
        } else {
            const bool blend = state.blendEnabled;
            const Color col = GetQbcColor(c);
            if (flags & 2) { // BF
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangle(img, ix1, iy1, w, h, col, blend);
            } else if (flags & 1) { // B
                const int32_t w = ix2 - ix1 + 1;
                const int32_t h = iy2 - iy1 + 1;
                DrawRectangleOutline(img, ix1, iy1, w, h, col, blend);
            } else {
                DrawLine(img, ix1, iy1, ix2, iy2, col, blend);
            }
        }
    }

} // namespace QBX
