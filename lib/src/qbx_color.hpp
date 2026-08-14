#pragma once

// Centralized QBX64 color and 32-bit image channel helpers.
//
// QBX64 stores 32-bit colors as 0xAARRGGBB in a uint32_t. On little-endian
// machines this is BGRA byte order in memory, which matches how the CPU shadow
// images are laid out. Raylib's Color struct and image loaders use logical
// red/green/blue/alpha, so the runtime needs to swap red and blue whenever it
// moves pixels between Raylib and QBX64.

#include "../external/raylib/include/raylib.h"

#include <cstdint>

namespace QBX {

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

    // In-place red/blue channel swap for an R8G8B8A8 image. This is an
    // involution: calling it twice returns the image to its original layout.
    // The image is converted to PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 first if
    // it is not already in that format.
    inline void ImageSwapRedBlue(Image &img) {
        if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
            return;
        }

        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            ImageFormat(&img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        }

        uint8_t *p = static_cast<uint8_t *>(img.data);
        const int32_t pixelCount = img.width * img.height;
        for (int32_t i = 0; i < pixelCount; ++i) {
            const uint8_t t = p[0];
            p[0] = p[2];
            p[2] = t;
            p += 4;
        }
    }

} // namespace QBX
