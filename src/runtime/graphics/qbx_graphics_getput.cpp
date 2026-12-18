// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <optional>

namespace QBX {

    namespace {

        struct GetPutInfo {
            int64_t bpp = 8;       // bits per pixel per plane
            int64_t planes = 1;    // number of bit planes
            uint32_t mask = 0xFFu; // per-pixel value mask
            bool is32Bit = false;

            int64_t RowBytes(int64_t width) const {
                if (is32Bit) {
                    return width * 4;
                }
                return ((width * bpp + 7) / 8) * planes;
            }

            int64_t RequiredBytes(int64_t width, int64_t height) const {
                return 4 + RowBytes(width) * height;
            }
        };

        GetPutInfo GetGetPutInfo(int64_t mode) {
            GetPutInfo info;
            const int32_t pixelSize = GraphicsContext::GetModePixelSize(mode);
            if (pixelSize == 4) {
                info.bpp = 32;
                info.planes = 1;
                info.mask = 0xFFFFFFFFu;
                info.is32Bit = true;
                return info;
            }

            const int32_t paletteSize = GraphicsContext::GetPaletteSize(mode);
            if (paletteSize <= 2) {
                info.bpp = 1;
                info.planes = 1;
                info.mask = 0x1u;
            } else if (paletteSize <= 4) {
                info.bpp = 2;
                info.planes = 1;
                info.mask = 0x3u;
            } else if (paletteSize <= 16) {
                info.bpp = 1;
                info.planes = 4;
                info.mask = 0xFu;
            } else {
                info.bpp = 8;
                info.planes = 1;
                info.mask = 0xFFu;
            }
            return info;
        }

        inline uint32_t ReadPixel(Image &img, int32_t x, int32_t y) {
            if (x < 0 || y < 0 || x >= img.width || y >= img.height || img.data == nullptr) {
                return 0;
            }
            if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
                return static_cast<const uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)];
            }
            if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                const std::size_t offset = (static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)) * 4;
                uint32_t value = 0;
                std::memcpy(&value, static_cast<const uint8_t *>(img.data) + offset, sizeof(value));
                return value;
            }
            return 0;
        }

        uint32_t ReadPackedPixel(const uint8_t *data, const GetPutInfo &info, int64_t width, int64_t x, int64_t y) {
            if (info.is32Bit) {
                const std::size_t offset = 4 + (static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)) * 4;
                uint32_t value = 0;
                std::memcpy(&value, data + offset, sizeof(value));
                return value;
            }

            if (info.bpp == 8 && info.planes == 1) {
                return data[4 + static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)];
            }

            if (info.planes == 1) {
                const int64_t stride = info.RowBytes(width);
                const std::size_t byteOffset = 4 + static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x * info.bpp / 8);
                const uint8_t byte = data[byteOffset];
                if (info.bpp == 1) {
                    const int32_t shift = 7 - (static_cast<int32_t>(x) % 8);
                    return (byte >> shift) & 0x1u;
                }
                if (info.bpp == 2) {
                    const int32_t shift = 6 - (static_cast<int32_t>(x) % 4) * 2;
                    return (byte >> shift) & 0x3u;
                }
                return byte;
            }

            // Multi-plane (1 bpp, multiple planes): each plane contributes one bit of the palette index.
            const int64_t stride = (width + 7) / 8;
            uint32_t value = 0;
            for (int64_t p = 0; p < info.planes; ++p) {
                const std::size_t byteOffset = 4 + static_cast<std::size_t>(y * info.planes * stride + p * stride + x / 8);
                const int32_t shift = 7 - (static_cast<int32_t>(x) % 8);
                const uint8_t byte = data[byteOffset];
                if ((byte >> shift) & 1u) {
                    value |= (1u << p);
                }
            }
            return value & info.mask;
        }

        void WritePackedPixel(uint8_t *data, const GetPutInfo &info, int64_t width, int64_t x, int64_t y, uint32_t value) {
            if (info.is32Bit) {
                const std::size_t offset = 4 + (static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)) * 4;
                std::memcpy(data + offset, &value, sizeof(value));
                return;
            }

            if (info.bpp == 8 && info.planes == 1) {
                data[4 + static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)] = static_cast<uint8_t>(value & info.mask);
                return;
            }

            if (info.planes == 1) {
                const int64_t stride = info.RowBytes(width);
                const std::size_t byteOffset = 4 + static_cast<std::size_t>(y) * stride + static_cast<std::size_t>(x * info.bpp / 8);
                if (info.bpp == 1) {
                    const int32_t shift = 7 - (static_cast<int32_t>(x) % 8);
                    data[byteOffset] = static_cast<uint8_t>((data[byteOffset] & ~(0x1u << shift)) | ((value & 0x1u) << shift));
                    return;
                }
                if (info.bpp == 2) {
                    const int32_t shift = 6 - (static_cast<int32_t>(x) % 4) * 2;
                    data[byteOffset] = static_cast<uint8_t>((data[byteOffset] & ~(0x3u << shift)) | ((value & 0x3u) << shift));
                    return;
                }
                data[byteOffset] = static_cast<uint8_t>(value & info.mask);
                return;
            }

            // Multi-plane.
            const int64_t stride = (width + 7) / 8;
            for (int64_t p = 0; p < info.planes; ++p) {
                const std::size_t byteOffset = 4 + static_cast<std::size_t>(y * info.planes * stride + p * stride + x / 8);
                const int32_t shift = 7 - (static_cast<int32_t>(x) % 8);
                if ((value >> p) & 1u) {
                    data[byteOffset] |= static_cast<uint8_t>(0x1u << shift);
                } else {
                    data[byteOffset] &= static_cast<uint8_t>(~(0x1u << shift));
                }
            }
        }

        inline uint32_t ApplyAction(uint32_t src, uint32_t dst, int32_t action, const GetPutInfo &info) {
            switch (action) {
            case 1: // PSET
                return src & info.mask;
            case 2: // PRESET
                return (~src) & info.mask;
            case 3: // AND
                return (src & dst) & info.mask;
            case 4: // OR
                return (src | dst) & info.mask;
            case 0: // XOR (default)
            default:
                return (src ^ dst) & info.mask;
            }
        }

        inline void DrawPutPixel(Image &img, const GraphicsContext::ImageState &state, int32_t x, int32_t y, uint32_t color, const GetPutInfo &info) {
            if (info.is32Bit) {
                DrawPixel(img, x, y, ColorToBgra(color), state.blendEnabled);
            } else {
                DrawPixel(img, x, y, static_cast<uint8_t>(color & info.mask));
            }
        }

    } // namespace

    void Graphics::Get(float x1f, float y1f, float x2f, float y2f, void *buffer, int64_t bufferBytes) {
        if (buffer == nullptr || bufferBytes < 4) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);
        float mx1 = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, x1f, 0) : x1f;
        float my1 = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, y1f, 1) : y1f;
        float mx2 = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, x2f, 0) : x2f;
        float my2 = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, y2f, 1) : y2f;
        if (state.hasView && !state.viewScreen) {
            mx1 += static_cast<float>(state.viewMinX);
            my1 += static_cast<float>(state.viewMinY);
            mx2 += static_cast<float>(state.viewMinX);
            my2 += static_cast<float>(state.viewMinY);
        }

        int32_t x1 = static_cast<int32_t>(std::lround(mx1));
        int32_t y1 = static_cast<int32_t>(std::lround(my1));
        int32_t x2 = static_cast<int32_t>(std::lround(mx2));
        int32_t y2 = static_cast<int32_t>(std::lround(my2));

        if (x1 > x2) {
            std::swap(x1, x2);
        }
        if (y1 > y2) {
            std::swap(y1, y2);
        }

        const int64_t width = static_cast<int64_t>(x2 - x1 + 1);
        const int64_t height = static_cast<int64_t>(y2 - y1 + 1);
        if (width <= 0 || height <= 0) {
            return;
        }

        const GetPutInfo info = GetGetPutInfo(state.mode);

        if (bufferBytes < info.RequiredBytes(width, height)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        uint8_t *data = static_cast<uint8_t *>(buffer);
        const int16_t w16 = static_cast<int16_t>(width);
        const int16_t h16 = static_cast<int16_t>(height);
        std::memcpy(data, &w16, sizeof(w16));
        std::memcpy(data + 2, &h16, sizeof(h16));

        for (int64_t y = 0; y < height; ++y) {
            const int32_t sy = y1 + static_cast<int32_t>(y);
            for (int64_t x = 0; x < width; ++x) {
                const int32_t sx = x1 + static_cast<int32_t>(x);
                const uint32_t pixel = ReadPixel(img, sx, sy);
                WritePackedPixel(data, info, width, x, y, pixel);
            }
        }
    }

    void Graphics::Put(float xf, float yf, const void *buffer, int64_t bufferBytes, int32_t action, bool clip, std::optional<uint32_t> omitColor) {
        if (buffer == nullptr || bufferBytes < 4) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        const uint8_t *data = static_cast<const uint8_t *>(buffer);
        int16_t w16 = 0;
        int16_t h16 = 0;
        std::memcpy(&w16, data, sizeof(w16));
        std::memcpy(&h16, data + 2, sizeof(h16));

        const int64_t srcWidth = w16;
        const int64_t srcHeight = h16;
        if (srcWidth <= 0 || srcHeight <= 0) {
            return;
        }

        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);
        const GetPutInfo info = GetGetPutInfo(state.mode);

        if (bufferBytes < info.RequiredBytes(srcWidth, srcHeight)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        float mx = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, xf, 0) : xf;
        float my = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, yf, 1) : yf;
        if (state.hasView && !state.viewScreen) {
            mx += static_cast<float>(state.viewMinX);
            my += static_cast<float>(state.viewMinY);
        }

        const int32_t x = static_cast<int32_t>(std::lround(mx));
        const int32_t y = static_cast<int32_t>(std::lround(my));

        int32_t destX1 = x;
        int32_t destY1 = y;
        int32_t destX2 = x + static_cast<int32_t>(srcWidth) - 1;
        int32_t destY2 = y + static_cast<int32_t>(srcHeight) - 1;

        if (!clip && (destX1 < 0 || destY1 < 0 || destX2 >= img.width || destY2 >= img.height)) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }

        int32_t srcX = 0;
        int32_t srcY = 0;
        int32_t copyWidth = static_cast<int32_t>(srcWidth);
        int32_t copyHeight = static_cast<int32_t>(srcHeight);

        if (clip) {
            if (destX1 < 0) {
                srcX = -destX1;
                copyWidth += destX1;
                destX1 = 0;
            }
            if (destY1 < 0) {
                srcY = -destY1;
                copyHeight += destY1;
                destY1 = 0;
            }
            if (destX1 + copyWidth > img.width) {
                copyWidth = img.width - destX1;
            }
            if (destY1 + copyHeight > img.height) {
                copyHeight = img.height - destY1;
            }
        }

        if (copyWidth <= 0 || copyHeight <= 0) {
            return;
        }

        for (int32_t row = 0; row < copyHeight; ++row) {
            const int32_t dy = destY1 + row;
            const int32_t sy = srcY + row;
            for (int32_t col = 0; col < copyWidth; ++col) {
                const int32_t dx = destX1 + col;
                const int32_t sx = srcX + col;

                const uint32_t src = ReadPackedPixel(data, info, srcWidth, sx, sy);
                if (omitColor.has_value() && src == omitColor.value()) {
                    continue;
                }

                const uint32_t dst = ReadPixel(img, dx, dy);
                const uint32_t result = ApplyAction(src, dst, action, info);
                DrawPutPixel(img, state, dx, dy, result, info);
            }
        }
    }

} // namespace QBX
