#pragma once

// Centralized QBX64 color and 32-bit image channel helpers.
//
// QBX64 stores 32-bit colors as 0xAARRGGBB in a uint32_t. On little-endian
// machines this is BGRA byte order in memory, which matches how the CPU shadow
// images are laid out. This header also defines the QBX Image/Color types used
// by the CPU rasterizers; Raylib types are only used at the GPU boundary.

#include "qbx_raylib_types.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace QBX {

    // Lightweight BGRA color type used by QBX software blitters.
    // The red byte is stored in b and the blue byte is in r to match the QBX
    // 0xAARRGGBB little-endian memory layout.
    struct Color {
        uint8_t r = 0;
        uint8_t g = 0;
        uint8_t b = 0;
        uint8_t a = 0;
    };

    // QBX image descriptor. The memory layout is identical to Raylib's Image,
    // so a QBX::Image can be converted to a ::Image at GPU upload boundaries.
    // Pixel data is owned by `owner`; `data` is a non-owning view that remains
    // valid as long as the Image (or any copy of it) exists.
    struct Image {
        void *data = nullptr;
        int32_t width = 0;
        int32_t height = 0;
        int32_t mipmaps = 1;
        int32_t format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        std::shared_ptr<void> owner;
    };

    // Common 32-bit color constants in QBX 0xAARRGGBB packing.
    inline constexpr uint32_t ColorTransparent = 0x00000000u;
    inline constexpr uint32_t ColorBlack = 0xFF000000u;
    inline constexpr uint32_t ColorWhite = 0xFFFFFFFFu;

    // Pack logical red/green/blue/alpha components into a QBX 32-bit color
    // value (0xAARRGGBB, i.e. little-endian BGRA bytes).
    inline constexpr uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 0xFFu) {
        return (static_cast<uint32_t>(a) << 24) |
               (static_cast<uint32_t>(r) << 16) |
               (static_cast<uint32_t>(g) << 8) |
               static_cast<uint32_t>(b);
    }

    // Extract individual channels from a QBX 32-bit color value.
    inline constexpr uint8_t ColorRed(uint32_t color) {
        return static_cast<uint8_t>((color >> 16) & 0xFFu);
    }

    inline constexpr uint8_t ColorGreen(uint32_t color) {
        return static_cast<uint8_t>((color >> 8) & 0xFFu);
    }

    inline constexpr uint8_t ColorBlue(uint32_t color) {
        return static_cast<uint8_t>(color & 0xFFu);
    }

    inline constexpr uint8_t ColorAlpha(uint32_t color) {
        return static_cast<uint8_t>((color >> 24) & 0xFFu);
    }

    // Replace the alpha channel of a QBX 32-bit color value.
    inline constexpr uint32_t SetColorAlpha(uint32_t color, uint8_t a) {
        return (color & 0xFFFFFFu) | (static_cast<uint32_t>(a) << 24);
    }

    // Convert a QBX 32-bit color value to a logical Raylib Color.
    inline constexpr ::Color ColorToRaylib(uint32_t color) {
        return ::Color{
            ColorRed(color),
            ColorGreen(color),
            ColorBlue(color),
            ColorAlpha(color),
        };
    }

    // Convert a QBX 32-bit color value to a QBX Color that uses the BGRA
    // in-memory layout (the red byte is stored in Color.b and the blue byte in
    // Color.r). This is the convention used by QBX's software blitters.
    inline constexpr Color ColorToBgra(uint32_t color) {
        return Color{
            ColorBlue(color),
            ColorGreen(color),
            ColorRed(color),
            ColorAlpha(color),
        };
    }

    // Convert a logical Raylib Color to a QBX 32-bit color value.
    inline constexpr uint32_t RaylibColorToValue(::Color c) {
        return PackColor(c.r, c.g, c.b, c.a);
    }

    // Convert a BGRA-memory QBX Color back to a QBX 32-bit color value.
    inline constexpr uint32_t BgraColorToValue(Color c) {
        return PackColor(c.b, c.g, c.r, c.a);
    }

    // Convert a BGRA QBX Color to a logical Raylib Color.
    inline constexpr ::Color BgraColorToRaylib(Color c) {
        return ColorToRaylib(BgraColorToValue(c));
    }

    // Convert a BGRA QBX Color to a Raylib Color while preserving the in-memory
    // byte layout (r=blue, g=green, b=red, a=alpha). This is what Raylib image
    // drawing functions expect when writing into a QBX BGRA image buffer.
    inline constexpr ::Color ColorToRaylibBgra(Color c) {
        return ::Color{c.r, c.g, c.b, c.a};
    }

    // Linearly interpolate between two BGRA QBX Colors.
    inline constexpr Color ColorLerp(Color c1, Color c2, float factor) {
        if (factor <= 0.0f) {
            return c1;
        }
        if (factor >= 1.0f) {
            return c2;
        }

        const auto lerpChannel = [factor](uint8_t a, uint8_t b) -> uint8_t {
            return static_cast<uint8_t>((1.0f - factor) * static_cast<float>(a) + factor * static_cast<float>(b));
        };

        return Color{
            lerpChannel(c1.r, c2.r),
            lerpChannel(c1.g, c2.g),
            lerpChannel(c1.b, c2.b),
            lerpChannel(c1.a, c2.a),
        };
    }

    // Blend two BGRA QBX Colors using the source alpha channel.
    // This matches Raylib's COLORALPHABLEND_INTEGERS implementation with a
    // white tint, so the returned alpha depends on both source and destination.
    inline constexpr Color AlphaBlend(Color dst, Color src) {
        if (src.a == 0) {
            return dst;
        }
        if (src.a == 255) {
            return src;
        }

        // Raylib uses alpha + 1 so that shifting by 8 (dividing by 256) covers
        // the full 0..255 range. Result alpha is then used to re-normalize the
        // premultiplied color channels.
        const uint32_t alpha = static_cast<uint32_t>(src.a) + 1;
        const uint32_t invAlpha = 256 - alpha;

        const uint32_t resultA = ((alpha * 256) + (static_cast<uint32_t>(dst.a) * invAlpha)) >> 8;
        if (resultA == 0) {
            return Color{0, 0, 0, 0};
        }

        return Color{
            static_cast<uint8_t>((((static_cast<uint32_t>(src.r) * alpha * 256) +
                                   (static_cast<uint32_t>(dst.r) * static_cast<uint32_t>(dst.a) * invAlpha)) /
                                 resultA) >>
                                8),
            static_cast<uint8_t>((((static_cast<uint32_t>(src.g) * alpha * 256) +
                                   (static_cast<uint32_t>(dst.g) * static_cast<uint32_t>(dst.a) * invAlpha)) /
                                 resultA) >>
                                8),
            static_cast<uint8_t>((((static_cast<uint32_t>(src.b) * alpha * 256) +
                                   (static_cast<uint32_t>(dst.b) * static_cast<uint32_t>(dst.a) * invAlpha)) /
                                 resultA) >>
                                8),
            static_cast<uint8_t>(resultA),
        };
    }

    // In-place red/blue channel swap for a 32-bit RGBA/BGRA pixel buffer.
    // This is an involution: calling it twice returns the buffer to its original
    // layout. Each element is treated as 0xAARRGGBB in little-endian byte order,
    // i.e. BGRA bytes, so this swaps the red and blue channels.
    inline void SwapRedBlue(uint32_t *pixels, std::size_t count) {
        if (pixels == nullptr) {
            return;
        }

        for (std::size_t i = 0; i < count; ++i) {
            uint32_t c = pixels[i];
            // Keep alpha and green, swap red and blue.
            pixels[i] = (c & 0xFF00FF00u) | ((c >> 16) & 0x000000FFu) | ((c << 16) & 0x00FF0000u);
        }
    }

    // In-place red/blue channel swap for a 32-bit QBX Image.
    // The image is expected to be in a 32-bit pixel format (e.g. R8G8B8A8).
    inline void ImageSwapRedBlue(Image &img) {
        if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
            return;
        }

        SwapRedBlue(static_cast<uint32_t *>(img.data),
                    static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height));
    }

    // Return the number of bytes per pixel for a Raylib-compatible pixel format.
    // A return value of 0 means the format is compressed or unrecognized.
    inline int32_t GetPixelDataSize(int32_t width, int32_t height, int32_t format) {
        int32_t bpp = 0;
        switch (format) {
        case PIXELFORMAT_UNCOMPRESSED_GRAYSCALE:
            bpp = 8;
            break;
        case PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA:
        case PIXELFORMAT_UNCOMPRESSED_R5G6B5:
        case PIXELFORMAT_UNCOMPRESSED_R5G5B5A1:
        case PIXELFORMAT_UNCOMPRESSED_R4G4B4A4:
            bpp = 16;
            break;
        case PIXELFORMAT_UNCOMPRESSED_R8G8B8:
            bpp = 24;
            break;
        case PIXELFORMAT_UNCOMPRESSED_R8G8B8A8:
            bpp = 32;
            break;
        default:
            // Compressed or unknown formats report zero size.
            return 0;
        }
        const int64_t pixelCount = static_cast<int64_t>(width) * static_cast<int64_t>(height);
        const int64_t bits = pixelCount * bpp;
        const int64_t bytes = (bits + 7) / 8;
        return static_cast<int32_t>(bytes);
    }

    // Free a QBX image's pixel buffer and zero the pointer.
    // The buffer is reference counted through Image::owner, so resetting it here
    // releases the data when the last copy of the Image is destroyed.
    inline void FreeImageData(Image &img) {
        img.owner.reset();
        img.data = nullptr;
    }

    // Create a QBX Image with the given pixel format.
    // The pixel buffer is filled with `fill` for each byte.
    inline Image CreateImage(int32_t width, int32_t height, int32_t format, uint8_t fill = 0) {
        if (width <= 0 || height <= 0) {
            return Image{};
        }

        const int32_t totalBytes = GetPixelDataSize(width, height, format);
        if (totalBytes <= 0) {
            return Image{};
        }

        auto pixels = std::make_shared<std::vector<uint8_t>>(static_cast<std::size_t>(totalBytes), fill);
        Image img{};
        img.data = pixels->data();
        img.width = width;
        img.height = height;
        img.mipmaps = 1;
        img.format = format;
        img.owner = pixels;
        return img;
    }

    // Create a QBX Image with 32-bit R8G8B8A8 pixels.
    // The pixel buffer is zero-initialized and, if color is non-zero, filled
    // with the given QBX 32-bit packed color value (0xAARRGGBB).
    inline Image CreateImage(int32_t width, int32_t height, uint32_t color = ColorTransparent) {
        if (width <= 0 || height <= 0) {
            return Image{};
        }

        const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        auto pixels = std::make_shared<std::vector<uint32_t>>(pixelCount, 0);
        if (color != 0) {
            std::fill(pixels->begin(), pixels->end(), color);
        }

        Image img{};
        img.data = pixels->data();
        img.width = width;
        img.height = height;
        img.mipmaps = 1;
        img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        img.owner = pixels;
        return img;
    }

    // Convert a QBX Image to a Raylib Image for GPU upload. The pixel data is
    // not copied; the returned ::Image shares the same buffer.
    inline ::Image ToRaylibImage(const Image &img) {
        return ::Image{
            img.data,
            img.width,
            img.height,
            img.mipmaps,
            img.format,
        };
    }

    // Convert a Raylib Image to a QBX Image. The pixel data is not copied.
    inline Image FromRaylibImage(const ::Image &img) {
        return Image{
            img.data,
            img.width,
            img.height,
            img.mipmaps,
            img.format,
            nullptr,
        };
    }

} // namespace QBX
