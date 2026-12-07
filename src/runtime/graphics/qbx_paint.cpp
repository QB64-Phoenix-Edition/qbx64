// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include <cstdint>
#include <cstring>
#include <queue>
#include <vector>

namespace QBX {

    namespace {
        uint32_t TileColor(const DString &tile, int32_t mode, int32_t x, int32_t y, bool isIndexed) {
            int64_t len = tile.Length();
            if (len <= 0) {
                return isIndexed ? 0 : 0xFFFFFFFF;
            }

            uint32_t index = 0;
            switch (mode) {
            case 1:
            case 7:
            case 8:
            case 9:
            case 12: { // 4 bits per pixel
                int32_t sx = 8;
                int32_t sy = static_cast<int32_t>((len + 3) >> 2);
                if (sy < 1) {
                    sy = 1;
                }
                int32_t tx = x % sx;
                if (tx < 0) {
                    tx += sx;
                }
                int32_t ty = y % sy;
                if (ty < 0) {
                    ty += sy;
                }
                int32_t base = ty * 4;
                for (int32_t i = 0; i < 4; ++i) {
                    int64_t b = base + i;
                    if (b < len) {
                        uint8_t byte = static_cast<uint8_t>(tile.Data()[b]);
                        if (byte & (1 << (7 - tx))) {
                            index |= (1u << i);
                        }
                    }
                }
                return isIndexed ? index : BgraColorToValue(GetQbcColor(index));
            }
            case 2: { // 1 bit per pixel
                int32_t sx = 8;
                int32_t sy = static_cast<int32_t>(len);
                int32_t tx = x % sx;
                int32_t ty = y % sy;
                if (ty < 0) {
                    ty += sy;
                }
                uint8_t byte = static_cast<uint8_t>(tile.Data()[ty]);
                index = (byte >> (7 - tx)) & 1;
                return isIndexed ? index : BgraColorToValue(GetQbcColor(index));
            }
            case 13: { // 8 bits per pixel
                int32_t sy = static_cast<int32_t>(len);
                int32_t ty = y % sy;
                if (ty < 0) {
                    ty += sy;
                }
                index = static_cast<uint8_t>(tile.Data()[ty]);
                return isIndexed ? index : BgraColorToValue(GetQbcColor(index));
            }
            default:
                // 32-bit or unknown mode: use the first four bytes as a solid color.
                if (len >= 4) {
                    std::memcpy(&index, tile.Data(), sizeof(index));
                } else {
                    index = static_cast<uint8_t>(tile.Data()[0]);
                }
                return isIndexed ? index : BgraColorToValue(GetQbcColor(index));
            }
        }
    } // namespace

    void Graphics::Paint(float x, float y, std::optional<uint32_t> fillColor, std::optional<uint32_t> borderColor) {
        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }

        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);
        float mx = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, x, 0) : x;
        float my = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, y, 1) : y;
        if (state.hasView && !state.viewScreen) {
            mx += static_cast<float>(state.viewMinX);
            my += static_cast<float>(state.viewMinY);
        }
        const int32_t ix = static_cast<int32_t>(std::lround(mx));
        const int32_t iy = static_cast<int32_t>(std::lround(my));
        const int32_t w = img.width;
        const int32_t h = img.height;
        const int32_t minX = state.hasView ? state.viewMinX : 0;
        const int32_t maxX = state.hasView ? state.viewMaxX : w - 1;
        const int32_t minY = state.hasView ? state.viewMinY : 0;
        const int32_t maxY = state.hasView ? state.viewMaxY : h - 1;
        if (ix < minX || iy < minY || ix > maxX || iy > maxY) {
            return;
        }

        const bool isIndexed = img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
        const std::vector<uint32_t> &palette = state.palette;

        auto setPixel = [&](int32_t px, int32_t py, uint32_t value) {
            if (isIndexed) {
                DrawPixel(img, px, py, static_cast<uint8_t>(value));
            } else {
                DrawPixel(img, px, py, GetQbcColor(value), state.blendEnabled);
            }
        };

        const uint32_t rawFill = fillColor.has_value() ? fillColor.value() : ForegroundColor();
        const uint32_t fill = isIndexed ? ResolveColorIndex(rawFill, palette) : BgraColorToValue(GetQbcColor(rawFill));
        const uint32_t target = PixelAt(img, ix, iy);
        const uint32_t border = borderColor.has_value()
                                    ? (isIndexed ? ResolveColorIndex(borderColor.value(), palette) : BgraColorToValue(GetQbcColor(borderColor.value())))
                                    : target;

        if (target == fill) {
            return;
        }

        std::vector<uint8_t> done(static_cast<std::size_t>(w) * h, 0);
        std::queue<std::pair<int32_t, int32_t>> q;
        q.emplace(ix, iy);
        done[static_cast<std::size_t>(iy) * w + ix] = 1;
        setPixel(ix, iy, fill);

        const bool hasBorder = borderColor.has_value();
        const int32_t dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        while (!q.empty()) {
            auto [cx, cy] = q.front();
            q.pop();

            for (const auto &d : dirs) {
                int32_t nx = cx + d[0];
                int32_t ny = cy + d[1];
                if (nx < minX || ny < minY || nx > maxX || ny > maxY) {
                    continue;
                }
                std::size_t off = static_cast<std::size_t>(ny) * w + nx;
                if (done[off]) {
                    continue;
                }
                done[off] = 1;

                uint32_t p = PixelAt(img, nx, ny);
                if (hasBorder ? (p != border) : (p == target)) {
                    setPixel(nx, ny, fill);
                    q.emplace(nx, ny);
                }
            }
        }
    }

    void Graphics::Paint(float x, float y, const DString &tile, std::optional<uint32_t> borderColor) {
        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }

        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);
        float mx = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, x, 0) : x;
        float my = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, y, 1) : y;
        if (state.hasView && !state.viewScreen) {
            mx += static_cast<float>(state.viewMinX);
            my += static_cast<float>(state.viewMinY);
        }
        const int32_t ix = static_cast<int32_t>(std::lround(mx));
        const int32_t iy = static_cast<int32_t>(std::lround(my));
        const int32_t w = img.width;
        const int32_t h = img.height;
        const int32_t minX = state.hasView ? state.viewMinX : 0;
        const int32_t maxX = state.hasView ? state.viewMaxX : w - 1;
        const int32_t minY = state.hasView ? state.viewMinY : 0;
        const int32_t maxY = state.hasView ? state.viewMaxY : h - 1;
        if (ix < minX || iy < minY || ix > maxX || iy > maxY) {
            return;
        }

        const int32_t mode = GraphicsInternal::GetMode(destHandle);
        const bool isIndexed = img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
        const std::vector<uint32_t> &palette = state.palette;

        auto setPixel = [&](int32_t px, int32_t py, uint32_t value) {
            if (isIndexed) {
                DrawPixel(img, px, py, static_cast<uint8_t>(value));
            } else {
                DrawPixel(img, px, py, GetQbcColor(value), state.blendEnabled);
            }
        };

        const uint32_t start = PixelAt(img, ix, iy);
        const uint32_t border = borderColor.has_value()
                                    ? (isIndexed ? ResolveColorIndex(borderColor.value(), palette) : BgraColorToValue(GetQbcColor(borderColor.value())))
                                    : start;

        if (borderColor.has_value() && start == border) {
            return;
        }

        std::vector<uint8_t> done(static_cast<std::size_t>(w) * h, 0);
        std::queue<std::pair<int32_t, int32_t>> q;
        q.emplace(ix, iy);
        done[static_cast<std::size_t>(iy) * w + ix] = 1;
        setPixel(ix, iy, TileColor(tile, mode, ix, iy, isIndexed));

        const bool hasBorder = borderColor.has_value();
        const int32_t dirs[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
        while (!q.empty()) {
            auto [cx, cy] = q.front();
            q.pop();

            for (const auto &d : dirs) {
                int32_t nx = cx + d[0];
                int32_t ny = cy + d[1];
                if (nx < minX || ny < minY || nx > maxX || ny > maxY) {
                    continue;
                }
                std::size_t off = static_cast<std::size_t>(ny) * w + nx;
                if (done[off]) {
                    continue;
                }
                done[off] = 1;

                uint32_t p = PixelAt(img, nx, ny);
                if (hasBorder ? (p != border) : (p == start)) {
                    setPixel(nx, ny, TileColor(tile, mode, nx, ny, isIndexed));
                    q.emplace(nx, ny);
                }
            }
        }
    }

} // namespace QBX
