// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace QBX {

    uint32_t Graphics::RGB(int32_t r, int32_t g, int32_t b, int32_t a, int64_t imageHandle, bool force32) {
        const uint32_t argb = PackColor(static_cast<uint8_t>(r), static_cast<uint8_t>(g), static_cast<uint8_t>(b), static_cast<uint8_t>(a));
        if (force32) {
            return argb;
        }

        const int64_t handle = (imageHandle != 0) ? imageHandle : GetDest();
        const int64_t mode = GraphicsContext::Instance().GetMode(handle);
        if (mode == 32 || mode == 33 || mode == 0) {
            return argb;
        }

        // In paletted modes, _RGB returns the nearest palette index.
        const std::vector<uint32_t> &palette = GraphicsContext::Instance().GetImageState(handle).palette;
        return static_cast<uint32_t>(ResolveColorIndex(argb, palette));
    }

    uint32_t Graphics::RGBA(int32_t r, int32_t g, int32_t b, int32_t a, int64_t imageHandle) {
        return RGB(r, g, b, a, imageHandle, false);
    }

    int32_t Graphics::Red(uint32_t color, int64_t imageHandle) {
        const int64_t handle = (imageHandle != 0) ? imageHandle : GetDest();
        const int64_t mode = GraphicsContext::Instance().GetMode(handle);
        const std::vector<uint32_t> &palette = GraphicsContext::Instance().GetImageState(handle).palette;
        if (mode != 32 && mode != 33 && mode != 0 && color < palette.size()) {
            color = palette[color];
        }
        return static_cast<int32_t>(ColorRed(color));
    }

    int32_t Graphics::Green(uint32_t color, int64_t imageHandle) {
        const int64_t handle = (imageHandle != 0) ? imageHandle : GetDest();
        const int64_t mode = GraphicsContext::Instance().GetMode(handle);
        const std::vector<uint32_t> &palette = GraphicsContext::Instance().GetImageState(handle).palette;
        if (mode != 32 && mode != 33 && mode != 0 && color < palette.size()) {
            color = palette[color];
        }
        return static_cast<int32_t>(ColorGreen(color));
    }

    int32_t Graphics::Blue(uint32_t color, int64_t imageHandle) {
        const int64_t handle = (imageHandle != 0) ? imageHandle : GetDest();
        const int64_t mode = GraphicsContext::Instance().GetMode(handle);
        const std::vector<uint32_t> &palette = GraphicsContext::Instance().GetImageState(handle).palette;
        if (mode != 32 && mode != 33 && mode != 0 && color < palette.size()) {
            color = palette[color];
        }
        return static_cast<int32_t>(ColorBlue(color));
    }

    int32_t Graphics::Alpha(uint32_t color, int64_t imageHandle) {
        const int64_t handle = (imageHandle != 0) ? imageHandle : GetDest();
        // In non-32-bit palette/text modes the alpha channel is not stored in the color.
        if (GraphicsContext::Instance().GetMode(handle) != 32) {
            return 255;
        }
        return static_cast<int32_t>(ColorAlpha(color));
    }

    uint32_t Graphics::HSB(int32_t hue, int32_t saturation, int32_t brightness, int32_t alpha) {
        return HSBA(hue, saturation, brightness, alpha, 0);
    }

    uint32_t Graphics::HSBA(int32_t hue, int32_t saturation, int32_t brightness, int32_t alpha, int64_t imageHandle) {
        (void)imageHandle;
        // The alpha argument is a percentage (0-100), not a raw 0-255 value.
        alpha = std::clamp(static_cast<int32_t>(std::lround(static_cast<double>(alpha) * 255.0 / 100.0)), 0, 255);
        if (saturation <= 0 || brightness <= 0) {
            const uint8_t v = static_cast<uint8_t>(std::clamp(brightness * 255 / 100, 0, 255));
            return PackColor(v, v, v, static_cast<uint8_t>(alpha));
        }

        double h = std::fmod(static_cast<double>(hue), 360.0);
        if (h < 0.0) {
            h += 360.0;
        }
        const double s = std::clamp(static_cast<double>(saturation) / 100.0, 0.0, 1.0);
        const double v = std::clamp(static_cast<double>(brightness) / 100.0, 0.0, 1.0);
        const double c = v * s;
        const double hPrime = h / 60.0;
        const int sector = static_cast<int>(hPrime);
        const double x = c * (1.0 - std::abs(std::fmod(hPrime, 2.0) - 1.0));
        const double m = v - c;

        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        switch (sector % 6) {
        case 0:
            r = c;
            g = x;
            b = 0.0;
            break;
        case 1:
            r = x;
            g = c;
            b = 0.0;
            break;
        case 2:
            r = 0.0;
            g = c;
            b = x;
            break;
        case 3:
            r = 0.0;
            g = x;
            b = c;
            break;
        case 4:
            r = x;
            g = 0.0;
            b = c;
            break;
        case 5:
            r = c;
            g = 0.0;
            b = x;
            break;
        }

        const auto channel = [](double value) -> uint32_t {
            return static_cast<uint32_t>(std::clamp(static_cast<int32_t>(std::lround(value * 255.0)), 0, 255));
        };

        return PackColor(static_cast<uint8_t>(channel(r + m)), static_cast<uint8_t>(channel(g + m)), static_cast<uint8_t>(channel(b + m)),
                         static_cast<uint8_t>(alpha));
    }

    int32_t Graphics::Hue(uint32_t color, int64_t imageHandle) {
        (void)imageHandle;
        const int32_t r = static_cast<int32_t>(ColorRed(color));
        const int32_t g = static_cast<int32_t>(ColorGreen(color));
        const int32_t b = static_cast<int32_t>(ColorBlue(color));
        const int32_t maxC = std::max({r, g, b});
        const int32_t minC = std::min({r, g, b});
        const int32_t diff = maxC - minC;
        if (diff == 0 || maxC == 0) {
            return 0;
        }

        double h = 0.0;
        const double diffD = static_cast<double>(diff);
        if (maxC == r) {
            h = 60.0 * (std::fmod((static_cast<double>(g - b) / diffD), 6.0));
        } else if (maxC == g) {
            h = 60.0 * ((static_cast<double>(b - r) / diffD) + 2.0);
        } else {
            h = 60.0 * ((static_cast<double>(r - g) / diffD) + 4.0);
        }
        if (h < 0.0) {
            h += 360.0;
        }
        return static_cast<int32_t>(std::lround(h));
    }

    int32_t Graphics::Saturation(uint32_t color, int64_t imageHandle) {
        (void)imageHandle;
        const int32_t r = static_cast<int32_t>(ColorRed(color));
        const int32_t g = static_cast<int32_t>(ColorGreen(color));
        const int32_t b = static_cast<int32_t>(ColorBlue(color));
        const int32_t maxC = std::max({r, g, b});
        const int32_t minC = std::min({r, g, b});
        if (maxC == 0) {
            return 0;
        }
        const double s = (static_cast<double>(maxC - minC) * 100.0) / static_cast<double>(maxC);
        return static_cast<int32_t>(std::lround(s));
    }

    int32_t Graphics::Brightness(uint32_t color, int64_t imageHandle) {
        (void)imageHandle;
        const int32_t r = static_cast<int32_t>(ColorRed(color));
        const int32_t g = static_cast<int32_t>(ColorGreen(color));
        const int32_t b = static_cast<int32_t>(ColorBlue(color));
        const int32_t maxC = std::max({r, g, b});
        return static_cast<int32_t>(std::lround((static_cast<double>(maxC) * 100.0) / 255.0));
    }

} // namespace QBX
