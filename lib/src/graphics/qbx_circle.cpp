#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"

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
        const GraphicsContext::ImageState &state = GraphicsContext::Instance().GetImageState(destHandle);

        float cx = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, static_cast<float>(x), 0) : static_cast<float>(x);
        float cy = state.hasWindow ? GraphicsContext::Instance().PMap(destHandle, static_cast<float>(y), 1) : static_cast<float>(y);
        if (state.hasView && !state.viewScreen) {
            cx += static_cast<float>(state.viewMinX);
            cy += static_cast<float>(state.viewMinY);
        }
        int32_t ix = RoundCenter(cx);
        int32_t iy = RoundCenter(cy);

        double scaledR = r;
        if (state.hasWindow) {
            float r0 = GraphicsContext::Instance().PMap(destHandle, 0.0f, 0);
            float r1 = GraphicsContext::Instance().PMap(destHandle, static_cast<float>(r), 0);
            scaledR = std::abs(static_cast<double>(r1 - r0));
        }

        const bool isIndexed = img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
        const uint8_t index = isIndexed ? ResolveColorIndex(drawColor, state.palette) : 0;
        const Color c = isIndexed ? Color{} : GetQbcColor(drawColor);
        const bool blend = isIndexed ? false : state.blendEnabled;

        if (flags & 4) {
            const int32_t rInt = RoundCenter(scaledR);
            if (!state.hasView) {
                if (isIndexed) {
                    DrawCircleFilled(img, ix, iy, rInt, index);
                } else {
                    DrawCircleFilled(img, ix, iy, rInt, c, blend);
                }
            } else {
                auto drawClippedHLine = [&](int32_t x1, int32_t x2, int32_t row) {
                    if (row < state.viewMinY || row > state.viewMaxY) {
                        return;
                    }
                    if (x1 > x2) {
                        std::swap(x1, x2);
                    }
                    const int32_t startX = std::max(x1, state.viewMinX);
                    const int32_t endX = std::min(x2, state.viewMaxX);
                    for (int32_t px = startX; px <= endX; ++px) {
                        if (isIndexed) {
                            DrawPixel(img, px, row, index);
                        } else {
                            DrawPixel(img, px, row, c, blend);
                        }
                    }
                };

                if (rInt <= 0) {
                    drawClippedHLine(ix, ix, iy);
                } else {
                    int32_t curY = rInt;
                    int32_t curX = 0;
                    int32_t d = 3 - 2 * rInt;
                    while (curY >= curX) {
                        drawClippedHLine(ix - curY, ix + curY, iy - curX);
                        drawClippedHLine(ix - curY, ix + curY, iy + curX);
                        drawClippedHLine(ix - curX, ix + curX, iy - curY);
                        drawClippedHLine(ix - curX, ix + curX, iy + curY);
                        ++curX;
                        if (d > 0) {
                            --curY;
                            d += 4 * (curX - curY) + 10;
                        } else {
                            d += 4 * curX + 6;
                        }
                    }
                }
            }
            return;
        }

        int32_t mode = GraphicsInternal::GetMode(destHandle);
        double a = aspect.value_or(DefaultAspect(mode));

        double xspan = scaledR;
        double yspan = scaledR;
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

        double circumference = kTwoPi * scaledR;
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

        auto PlotPoint = [&](int32_t px, int32_t py) {
            if (state.hasView && (px < state.viewMinX || px > state.viewMaxX || py < state.viewMinY || py > state.viewMaxY)) {
                return;
            }
            if (isIndexed) {
                DrawPixel(img, px, py, index);
            } else {
                DrawPixel(img, px, py, c, blend);
            }
        };

        auto Plot4 = [&](int32_t x2, int32_t y2) {
            PlotPoint(ix + x2, iy + y2);
            PlotPoint(ix - x2, iy + y2);
            PlotPoint(ix - x2, iy - y2);
            PlotPoint(ix + x2, iy - y2);
        };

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
                Plot4(lastchecked_x, lastchecked_y);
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
                Plot4(lastchecked_x, lastchecked_y);
                break;
            }

            double px2 = px * cosb + py * sinb;
            py = py * cosb - px * sinb;
            px = px2;
        }
    }

} // namespace QBX
