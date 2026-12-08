// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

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
        SetCursor(static_cast<float>(x), static_cast<float>(y));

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

        auto DrawRadialLine = [&](int32_t x2, int32_t y2) {
            int32_t x1 = ix;
            int32_t y1 = iy;
            int32_t dx = std::abs(x2 - x1);
            int32_t dy = std::abs(y2 - y1);
            int32_t sx = (x1 < x2) ? 1 : -1;
            int32_t sy = (y1 < y2) ? 1 : -1;
            int32_t err = dx - dy;
            while (true) {
                PlotPoint(x1, y1);
                if (x1 == x2 && y1 == y2) {
                    break;
                }
                const int32_t e2 = 2 * err;
                if (e2 > -dy) {
                    err -= dy;
                    x1 += sx;
                }
                if (e2 < dx) {
                    err += dx;
                    y1 += sy;
                }
            }
        };

        // Partial arc / sector sweep when start or end angles are provided.
        if (start.has_value() || end.has_value()) {
            double s = start.value_or(0.0);
            double e = end.value_or(kTwoPi);
            bool drawStartRay = false;
            bool drawEndRay = false;
            if (s < 0.0) {
                drawStartRay = true;
                s = -s;
            }
            if (e < 0.0) {
                drawEndRay = true;
                e = -e;
            }

            const double rawSpan = std::abs(e - s);
            auto wrapAngle = [](double ang) {
                double m = std::fmod(ang, kTwoPi);
                if (m < 0.0) {
                    m += kTwoPi;
                }
                return m;
            };
            double sNorm = wrapAngle(s);
            double eNorm = wrapAngle(e);
            if (rawSpan >= kTwoPi - 1e-6) {
                eNorm = sNorm + kTwoPi;
            } else if (eNorm < sNorm) {
                eNorm += kTwoPi;
            }

            const double arcSweep = eNorm - sNorm;
            const double maxRadius = std::max(xspan, yspan);
            const int32_t steps = std::max<int32_t>(1, static_cast<int32_t>(std::ceil(maxRadius * arcSweep * 2.0)) + 2);

            int32_t prevPx = std::numeric_limits<int32_t>::min();
            int32_t prevPy = std::numeric_limits<int32_t>::min();
            for (int32_t step = 0; step <= steps; ++step) {
                const double t = static_cast<double>(step) / static_cast<double>(steps);
                const double theta = sNorm + arcSweep * t;
                const int32_t px = ix + RoundCenter(std::cos(theta) * xspan);
                const int32_t py = iy - RoundCenter(std::sin(theta) * yspan);
                if (px != prevPx || py != prevPy) {
                    PlotPoint(px, py);
                    prevPx = px;
                    prevPy = py;
                }
            }

            if (drawStartRay) {
                const int32_t sx = ix + RoundCenter(std::cos(sNorm) * xspan);
                const int32_t sy = iy - RoundCenter(std::sin(sNorm) * yspan);
                DrawRadialLine(sx, sy);
            }
            if (drawEndRay) {
                const int32_t ex = ix + RoundCenter(std::cos(eNorm) * xspan);
                const int32_t ey = iy - RoundCenter(std::sin(eNorm) * yspan);
                DrawRadialLine(ex, ey);
            }
            return;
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
