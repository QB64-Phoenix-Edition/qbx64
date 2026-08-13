#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

#include "../external/raylib/include/raylib.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace QBX {

    namespace {
        constexpr double kPi = 3.14159265358979323846;
        constexpr double kTwoPi = 6.28318530717958647692;

        double DefaultAspect(int32_t mode) {
            switch (mode) {
            case 1:
            case 7:
            case 13:
                return 4.0 * (200.0 / 320.0) / 3.0;
            case 2:
            case 8:
                return 4.0 * (200.0 / 640.0) / 3.0;
            case 9:
            case 10:
                return 4.0 * (350.0 / 640.0) / 3.0;
            case 11:
            case 12:
                return 4.0 * (480.0 / 640.0) / 3.0;
            default:
                return 1.0;
            }
        }

        inline int32_t RoundCenter(double v) {
            if (v >= 0.0) {
                return static_cast<int32_t>(v + 0.5);
            }
            return static_cast<int32_t>(v - 0.5);
        }

        void Plot4(Image &img, int32_t ix, int32_t iy, int32_t x2, int32_t y2, Color c, bool blend) {
            DrawPixel(img, ix + x2, iy + y2, c, blend);
            DrawPixel(img, ix - x2, iy + y2, c, blend);
            DrawPixel(img, ix - x2, iy - y2, c, blend);
            DrawPixel(img, ix + x2, iy - y2, c, blend);
        }
    } // namespace

    void Graphics::Circle(double x, double y, double r, std::optional<uint32_t> color, std::optional<double> start, std::optional<double> end,
                          std::optional<double> aspect, int32_t flags) {
        (void)start;
        (void)end;

        const int64_t destHandle = GetDest();
        Image &img = GraphicsInternal::GetImage(destHandle);
        if (img.data == nullptr) {
            return;
        }

        if (r < 0.0) {
            r = -r;
        }

        const uint32_t drawColor = color.has_value() ? color.value() : ForegroundColor();
        const bool blend = GraphicsContext::Instance().GetImageState(destHandle).blendEnabled;

        if (flags & 4) {
            DrawCircleFilled(img, static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<int32_t>(r), GetQbcColor(drawColor), blend);
            return;
        }

        int32_t mode = GraphicsInternal::GetMode(destHandle);
        double a = aspect.value_or(DefaultAspect(mode));

        double xspan = r;
        double yspan = r;
        if (a >= 0.0) {
            if (a < 1.0) {
                yspan *= a;
            } else if (a > 1.0) {
                xspan /= a;
            }
        } else {
            if (a > -1.0) {
                yspan *= (1.0 + a);
            }
        }

        int32_t ix = RoundCenter(x);
        int32_t iy = RoundCenter(y);

        double circumference = kTwoPi * r;
        int32_t pixels = static_cast<int32_t>(circumference / 4.0 + 0.5);
        if (pixels < 1) {
            pixels = 1;
        }
        double arcinc = (kPi / 2.0) / pixels;
        double sinb = std::sin(arcinc);
        double cosb = std::cos(arcinc);

        double px = 1.0;
        double py = 0.0;
        int32_t i = 0;
        int32_t lastplotted_x = -1;
        int32_t lastplotted_y = -1;
        int32_t lastchecked_x = 0;
        int32_t lastchecked_y = 0;
        Color c = GetQbcColor(drawColor);

        while (true) {
            int32_t x2 = static_cast<int32_t>(px * xspan + 0.5);
            int32_t y2 = static_cast<int32_t>(py * yspan - 0.5);

            bool shouldPlot = false;
            if (i == 0) {
                lastchecked_x = x2;
                lastchecked_y = y2;
                shouldPlot = true;
            } else if (std::abs(x2 - lastplotted_x) >= 2 || std::abs(y2 - lastplotted_y) >= 2) {
                shouldPlot = true;
            }

            if (shouldPlot) {
                Plot4(img, ix, iy, lastchecked_x, lastchecked_y, c, blend);
                if (i > pixels) {
                    break;
                }
                lastplotted_x = lastchecked_x;
                lastplotted_y = lastchecked_y;
            }

            lastchecked_x = x2;
            lastchecked_y = y2;

            if (i > pixels) {
                break;
            }
            ++i;
            if (i > pixels) {
                // Final point: plot lastchecked and finish.
                Plot4(img, ix, iy, lastchecked_x, lastchecked_y, c, blend);
                break;
            }

            double px2 = px * cosb + py * sinb;
            py = py * cosb - px * sinb;
            px = px2;
        }
    }

} // namespace QBX
