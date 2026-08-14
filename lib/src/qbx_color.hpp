#pragma once

// Centralized QBX64 color and 32-bit image channel helpers.
//
// QBX64 stores 32-bit colors as 0xAARRGGBB in a uint32_t. On little-endian
// machines this is BGRA byte order in memory, which matches how the CPU shadow
// images are laid out. Raylib's Color struct and image loaders use logical
// red/green/blue/alpha, so the runtime needs to swap red and blue whenever it
// moves pixels between Raylib and QBX64.

#include "../external/raylib/include/raylib.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>

namespace QBX {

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

    // Convert a QBX 32-bit color value to a Raylib Color that uses the BGRA
    // in-memory layout (the red byte is stored in Color.b and the blue byte in
    // Color.r). This is the convention used by QBX's software blitters.
    inline constexpr ::Color ColorToBgra(uint32_t color) {
        return ::Color{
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

    // Convert a BGRA-memory Raylib Color back to a QBX 32-bit color value.
    inline constexpr uint32_t BgraColorToValue(::Color c) {
        return PackColor(c.b, c.g, c.r, c.a);
    }

    // Blend two BGRA-memory Raylib Colors using the source alpha channel.
    // This matches Raylib's COLORALPHABLEND_INTEGERS implementation with a
    // white tint, so the returned alpha depends on both source and destination.
    inline constexpr ::Color AlphaBlend(::Color dst, ::Color src) {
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
            return ::Color{0, 0, 0, 0};
        }

        const auto blendChannel = [&](uint32_t s, uint32_t d) -> uint8_t {
            return static_cast<uint8_t>((((s * alpha * 256) + (d * static_cast<uint32_t>(dst.a) * invAlpha)) / resultA) >> 8);
        };

        return ::Color{
            blendChannel(src.r, dst.r),
            blendChannel(src.g, dst.g),
            blendChannel(src.b, dst.b),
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

    // In-place red/blue channel swap for a 32-bit Raylib Image.
    // The image is expected to be in a 32-bit pixel format (e.g. R8G8B8A8).
    inline void ImageSwapRedBlue(Image &img) {
        if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
            return;
        }

        SwapRedBlue(static_cast<uint32_t *>(img.data), static_cast<std::size_t>(img.width) * static_cast<std::size_t>(img.height));
    }

    // Free a Raylib-style image's pixel buffer and zero the pointer.
    // All image data in the QBX runtime is allocated with malloc/calloc family
    // functions, so std::free is sufficient.
    inline void FreeImageData(Image &img) {
        if (img.data != nullptr) {
            std::free(img.data);
            img.data = nullptr;
        }
    }

    // Create a Raylib-style Image with 32-bit R8G8B8A8 pixels.
    // The pixel buffer is zero-initialized and, if color is non-zero, filled
    // with the given QBX 32-bit packed color value (0xAARRGGBB).
    inline Image CreateImage(int32_t width, int32_t height, uint32_t color = ColorTransparent) {
        if (width <= 0 || height <= 0) {
            return Image{};
        }

        const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        void *data = std::calloc(pixelCount, 4);
        if (data == nullptr) {
            return Image{};
        }

        if (color != 0) {
            std::fill(static_cast<uint32_t *>(data),
                      static_cast<uint32_t *>(data) + pixelCount,
                      color);
        }

        Image img{};
        img.data = data;
        img.width = width;
        img.height = height;
        img.mipmaps = 1;
        img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        return img;
    }

} // namespace QBX
