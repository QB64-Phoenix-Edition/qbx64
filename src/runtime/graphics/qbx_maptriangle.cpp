// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace QBX {

    namespace {

        constexpr uint32_t cSeamlessFlag = 1u;
        constexpr uint32_t cCullMask = 0x06u;
        constexpr uint32_t cCullShift = 1u;
        constexpr uint32_t cSmoothMask = 0x18u;
        constexpr uint32_t cSmoothShift = 3u;

        inline int32_t WrapInt(int32_t v, int32_t m) {
            if (m <= 0) {
                return 0;
            }
            v %= m;
            return v < 0 ? v + m : v;
        }

        inline int32_t WrapOrClampInt(int32_t v, int32_t m, bool seamless) {
            if (m <= 0) {
                return 0;
            }
            if (seamless) {
                v %= m;
                return v < 0 ? v + m : v;
            }
            return std::clamp(v, 0, m - 1);
        }

        Color SampleBilinear(const Image &img, float s, float t, bool seamless) {
            const int32_t w = img.width;
            const int32_t h = img.height;
            if (w <= 0 || h <= 0) {
                return Color{0, 0, 0, 0};
            }

            float fs = s;
            float ft = t;
            if (!seamless) {
                fs = std::clamp(s, 0.0f, static_cast<float>(w - 1));
                ft = std::clamp(t, 0.0f, static_cast<float>(h - 1));
            }

            const float fx = std::floor(fs);
            const float fy = std::floor(ft);
            int32_t ix0 = WrapOrClampInt(static_cast<int32_t>(fx), w, seamless);
            int32_t iy0 = WrapOrClampInt(static_cast<int32_t>(fy), h, seamless);
            int32_t ix1 = WrapOrClampInt(ix0 + 1, w, seamless);
            int32_t iy1 = WrapOrClampInt(iy0 + 1, h, seamless);

            const float tx = seamless ? (fs - fx) : ((ix0 < w - 1) ? (fs - fx) : 0.0f);
            const float ty = seamless ? (ft - fy) : ((iy0 < h - 1) ? (ft - fy) : 0.0f);

            const uint8_t *src = static_cast<const uint8_t *>(img.data);
            const auto pixel = [&](int32_t x, int32_t y) -> const uint8_t * {
                return src + (static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)) * 4;
            };

            const uint8_t *c00 = pixel(ix0, iy0);
            const uint8_t *c10 = pixel(ix1, iy0);
            const uint8_t *c01 = pixel(ix0, iy1);
            const uint8_t *c11 = pixel(ix1, iy1);

            const float w00 = (1.0f - tx) * (1.0f - ty);
            const float w10 = tx * (1.0f - ty);
            const float w01 = (1.0f - tx) * ty;
            const float w11 = tx * ty;

            Color c{};
            auto channel = [&](int i) -> uint8_t {
                const float v = c00[i] * w00 + c10[i] * w10 + c01[i] * w01 + c11[i] * w11 + 0.5f;
                return static_cast<uint8_t>(std::clamp(v, 0.0f, 255.0f));
            };
            c.r = channel(0);
            c.g = channel(1);
            c.b = channel(2);
            c.a = channel(3);
            return c;
        }

        Color SampleNearest(const Image &img, float s, float t, bool seamless) {
            const int32_t w = img.width;
            const int32_t h = img.height;
            if (w <= 0 || h <= 0) {
                return Color{0, 0, 0, 0};
            }

            const int32_t ix =
                seamless ? WrapInt(static_cast<int32_t>(std::floor(s + 0.5f)), w) : std::clamp(static_cast<int32_t>(std::floor(s + 0.5f)), 0, w - 1);
            const int32_t iy =
                seamless ? WrapInt(static_cast<int32_t>(std::floor(t + 0.5f)), h) : std::clamp(static_cast<int32_t>(std::floor(t + 0.5f)), 0, h - 1);
            const uint8_t *src = static_cast<const uint8_t *>(img.data);
            const uint8_t *p = src + (static_cast<std::size_t>(iy) * static_cast<std::size_t>(w) + static_cast<std::size_t>(ix)) * 4;
            return Color{p[0], p[1], p[2], p[3]};
        }

        inline float TriangleArea2(float ax, float ay, float bx, float by, float cx, float cy) {
            return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        }

    } // namespace

    void Graphics::MapTriangle(int64_t sourceHandle, float sx1, float sy1, float sx2, float sy2, float sx3, float sy3, int64_t destHandle, bool is3D, float dx1,
                               float dy1, float dz1, float dx2, float dy2, float dz2, float dx3, float dy3, float dz3, uint32_t flags) {
        if (Error::IsPending()) {
            return;
        }

        if (destHandle == -1) {
            destHandle = GetDest();
        }

        // Hardware sources are rendered into the _HARDWARE layer (or _HARDWARE1 when destHandle == 1)
        // unless the destination is already a hardware image.
        if (GraphicsContext::Instance().IsHardwareImage(sourceHandle) && !GraphicsContext::Instance().IsHardwareImage(destHandle)) {
            destHandle = (destHandle == 1) ? GraphicsContext::Instance().Hardware1LayerHandle() : GraphicsContext::Instance().HardwareLayerHandle();
            GraphicsContext::Instance().EnsureHardwareLayerSize(destHandle, GetWidth(GetDest()), GetHeight(GetDest()));
        }

        Image &src = GraphicsInternal::GetImage(sourceHandle);
        Image &dst = GraphicsInternal::GetImage(destHandle);
        if (src.data == nullptr || dst.data == nullptr) {
            return;
        }
        if (src.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 || dst.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            return;
        }

        const bool blend = GraphicsContext::Instance().GetImageState(destHandle).blendEnabled;
        const auto depthBuffer = is3D ? GraphicsContext::Instance().GetDepthBuffer(destHandle) : GraphicsContext::DepthBufferInfo{};
        const bool seamless = (flags & cSeamlessFlag) != 0u;
        const uint32_t smoothMode = (flags & cSmoothMask) >> cSmoothShift;
        const uint32_t cull = (flags & cCullMask) >> cCullShift;

        float sx[3] = {sx1, sx2, sx3};
        float sy[3] = {sy1, sy2, sy3};
        float vx[3] = {};
        float vy[3] = {};
        float vw[3] = {1.0f, 1.0f, 1.0f};

        const float dw = static_cast<float>(dst.width);
        const float dh = static_cast<float>(dst.height);

        if (is3D) {
            if (dz1 >= 0.0f || dz2 >= 0.0f || dz3 >= 0.0f) {
                return;
            }
            const float centerX = (dw - 1.0f) * 0.5f;
            const float centerY = (dh - 1.0f) * 0.5f;
            const float scaleX = dw * 0.5f;
            const float scaleY = dh * 0.5f;

            auto project = [&](float x, float y, float z, float &px, float &py, float &pw) {
                const float factor = -1.0f / z;
                px = centerX + x * scaleX * factor;
                py = centerY - y * scaleY * factor;
                pw = factor;
            };

            project(dx1, dy1, dz1, vx[0], vy[0], vw[0]);
            project(dx2, dy2, dz2, vx[1], vy[1], vw[1]);
            project(dx3, dy3, dz3, vx[2], vy[2], vw[2]);
        } else {
            vx[0] = dx1;
            vy[0] = dy1;
            vx[1] = dx2;
            vy[1] = dy2;
            vx[2] = dx3;
            vy[2] = dy3;
        }

        const float denom = (vy[1] - vy[2]) * (vx[0] - vx[2]) + (vx[2] - vx[1]) * (vy[0] - vy[2]);
        if (denom == 0.0f) {
            return;
        }

        // With screen y increasing downward, a positive denom means clockwise winding.
        if (cull == 1u && denom <= 0.0f) {
            return;
        }
        if (cull == 2u && denom >= 0.0f) {
            return;
        }

        bool useBilinear = false;
        if (smoothMode != 0u) {
            const float srcArea2 = std::abs(TriangleArea2(sx[0], sy[0], sx[1], sy[1], sx[2], sy[2]));
            const float dstArea2 = std::abs(TriangleArea2(vx[0], vy[0], vx[1], vy[1], vx[2], vy[2]));
            if (smoothMode == 1u) {
                useBilinear = true;
            } else if (smoothMode == 2u && srcArea2 > dstArea2) {
                useBilinear = true; // _SMOOTHSHRUNK: source is larger (shrunk on screen).
            } else if (smoothMode == 3u && srcArea2 < dstArea2) {
                useBilinear = true; // _SMOOTHSTRETCHED: source is smaller (stretched on screen).
            }
        }

        int32_t minX = static_cast<int32_t>(std::floor(std::min({vx[0], vx[1], vx[2]})));
        int32_t maxX = static_cast<int32_t>(std::ceil(std::max({vx[0], vx[1], vx[2]})));
        int32_t minY = static_cast<int32_t>(std::floor(std::min({vy[0], vy[1], vy[2]})));
        int32_t maxY = static_cast<int32_t>(std::ceil(std::max({vy[0], vy[1], vy[2]})));

        if (minX < 0) {
            minX = 0;
        }
        if (minY < 0) {
            minY = 0;
        }
        if (maxX >= dst.width) {
            maxX = dst.width - 1;
        }
        if (maxY >= dst.height) {
            maxY = dst.height - 1;
        }

        for (int32_t y = minY; y <= maxY; ++y) {
            for (int32_t x = minX; x <= maxX; ++x) {
                const float px = static_cast<float>(x);
                const float py = static_cast<float>(y);

                const float w1 = ((vy[1] - vy[2]) * (px - vx[2]) + (vx[2] - vx[1]) * (py - vy[2])) / denom;
                const float w2 = ((vy[2] - vy[0]) * (px - vx[2]) + (vx[0] - vx[2]) * (py - vy[2])) / denom;
                const float w3 = 1.0f - w1 - w2;

                if (w1 < -1e-5f || w2 < -1e-5f || w3 < -1e-5f) {
                    continue;
                }

                const float W = w1 * vw[0] + w2 * vw[1] + w3 * vw[2];
                if (W == 0.0f) {
                    continue;
                }

                if (depthBuffer.data != nullptr) {
                    const std::size_t depthIndex = static_cast<std::size_t>(y) * static_cast<std::size_t>(depthBuffer.width) + static_cast<std::size_t>(x);
                    if (W <= depthBuffer.data[depthIndex]) {
                        continue;
                    }
                    if (depthBuffer.mode == GraphicsContext::DepthBufferMode::On) {
                        depthBuffer.data[depthIndex] = W;
                    }
                }

                const float s = (w1 * vw[0] * sx[0] + w2 * vw[1] * sx[1] + w3 * vw[2] * sx[2]) / W;
                const float t = (w1 * vw[0] * sy[0] + w2 * vw[1] * sy[1] + w3 * vw[2] * sy[2]) / W;

                Color c = useBilinear ? SampleBilinear(src, s, t, seamless) : SampleNearest(src, s, t, seamless);
                DrawPixel(dst, x, y, c, blend);
            }
        }

        if (GraphicsContext::Instance().IsHardwareImage(destHandle)) {
            GraphicsContext::Instance().UploadImageToRenderTexture(destHandle);
        }
    }

} // namespace QBX
