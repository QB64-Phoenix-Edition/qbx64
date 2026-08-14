#pragma once

#include "qbx_color.hpp"
#include "qbx_graphics_context.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <vector>

namespace QBX {

    Color GetTextColor(uint32_t attr);

    inline Color GetQbcColor(uint32_t color) {
        // QB64 32-bit colors are 0xAARRGGBB.  Store them as BGRA in memory so a
        // little-endian uint32 read gives 0xAARRGGBB, matching _RED32/_GREEN32/
        // _BLUE32/_ALPHA32.  Color attributes 0-15 are mapped to the default QB
        // palette first, then packed into a Color the same way.
        uint32_t argb = color;
        if (color < 16) {
            static constexpr uint32_t palette[16] = {
                0xFF000000, 0xFF0000AA, 0xFF00AA00, 0xFF00AAAA, 0xFFAA0000, 0xFFAA00AA, 0xFFAA5500, 0xFFAAAAAA,
                0xFF555555, 0xFF5555FF, 0xFF55FF55, 0xFF55FFFF, 0xFFFF5555, 0xFFFF55FF, 0xFFFFFF55, 0xFFFFFFFF,
            };
            argb = palette[color];
        }
        return ColorToBgra(argb);
    }

    namespace GraphicsInternal {

        // Reference aliases into the GraphicsContext singleton storage.  These are
        // kept so existing per-method graphics .cpp files that access the vectors
        // directly continue to compile while the real state lives in the
        // GraphicsContext singleton.
        extern std::vector<Image> &g_images;
        extern std::vector<int64_t> &g_imageModes;
        extern std::vector<Texture2D> &g_textures;
        extern std::vector<std::size_t> &g_freeImageIndices;
        extern std::vector<uint8_t> &g_imageConsole;

        // QB64-PE image handles: 0 is screen page 0, positive values are screen
        // page numbers, and negative values are user image indices (-index).
        inline std::size_t ImageHandleToIndex(int64_t handle) {
            return GraphicsContext::Instance().ImageHandleToIndex(handle);
        }

        inline int64_t ImageHandleFromIndex(std::size_t index) {
            return GraphicsContext::Instance().ImageHandleFromIndex(index);
        }

        inline bool IsImageHandleValid(int64_t handle) {
            return GraphicsContext::Instance().IsImageHandleValid(handle);
        }

        inline bool IsConsoleImage(int64_t handle) {
            return GraphicsContext::Instance().IsConsoleImage(handle);
        }

        // Reuse a freed image slot or append a new one, returning its vector index.
        inline std::size_t AcquireImageSlot() {
            return GraphicsContext::Instance().AcquireImageSlot();
        }

        // Mark an image slot as unused so it can be reused.
        inline void ReleaseImageSlot(std::size_t index) {
            GraphicsContext::Instance().ReleaseImageSlot(index);
        }

        // Returns the CPU image for a handle, creating a default 640x480 black
        // image at index 0 if the image store is empty.
        inline Image &GetImage(int64_t handle) {
            return GraphicsContext::Instance().GetImage(handle);
        }

        // Returns the GPU texture for a handle, creating it from the CPU image
        // on demand. Must be called on the main thread.
        inline Texture2D &GetTexture(int64_t handle) {
            return GraphicsContext::Instance().GetTexture(handle);
        }

        inline int64_t GetMode(int64_t handle) {
            return GraphicsContext::Instance().GetMode(handle);
        }

        inline void SetMode(int64_t handle, int64_t mode) {
            GraphicsContext::Instance().SetMode(handle, mode);
        }

        // Font helpers are defined in qbx_textmode.cpp for the legacy
        // per-method rendering path.
        void LoadBuiltinFonts();
        void UnloadBuiltinFonts();
        const ::Font &GetFont(int64_t fontHeight);

    } // namespace GraphicsInternal

    // Pixel helpers used by the software-rendered graphics primitives.
    // QBX images use a BGRA in-memory layout (Color.r is the blue channel and
    // Color.b is the red channel) while the format field is reported as
    // Raylib's R8G8B8A8. Non-32-bit images are handled with simple fallbacks.
    inline void DrawPixel(Image &img, int32_t x, int32_t y, Color c, bool blend) {
        if (x < 0 || y < 0 || x >= img.width || y >= img.height || img.data == nullptr) {
            return;
        }

        const std::size_t offset =
            static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) +
            static_cast<std::size_t>(x);

        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            static_cast<uint8_t *>(img.data)[offset] = c.r;
            return;
        }

        if (img.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8) {
            uint8_t *p = static_cast<uint8_t *>(img.data) + offset * 3;
            p[0] = c.r;
            p[1] = c.g;
            p[2] = c.b;
            return;
        }

        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            return;
        }

        if (c.a == 0 && blend) {
            return;
        }

        uint8_t *p = static_cast<uint8_t *>(img.data) + offset * 4;
        if (!blend || c.a == 255) {
            p[0] = c.r;
            p[1] = c.g;
            p[2] = c.b;
            p[3] = c.a;
            return;
        }

        const Color dst{p[0], p[1], p[2], p[3]};
        const Color out = AlphaBlend(dst, c);
        p[0] = out.r;
        p[1] = out.g;
        p[2] = out.b;
        p[3] = out.a;
    }

    inline void DrawHLine(Image &img, int32_t x1, int32_t x2, int32_t y, Color c, bool blend) {
        if (y < 0 || y >= img.height) {
            return;
        }
        if (x1 > x2) {
            std::swap(x1, x2);
        }
        if (x1 >= img.width || x2 < 0) {
            return;
        }
        if (x1 < 0) {
            x1 = 0;
        }
        if (x2 >= img.width) {
            x2 = img.width - 1;
        }
        for (int32_t x = x1; x <= x2; ++x) {
            DrawPixel(img, x, y, c, blend);
        }
    }

    inline void DrawVLine(Image &img, int32_t y1, int32_t y2, int32_t x, Color c, bool blend) {
        if (x < 0 || x >= img.width) {
            return;
        }
        if (y1 > y2) {
            std::swap(y1, y2);
        }
        if (y1 >= img.height || y2 < 0) {
            return;
        }
        if (y1 < 0) {
            y1 = 0;
        }
        if (y2 >= img.height) {
            y2 = img.height - 1;
        }
        for (int32_t y = y1; y <= y2; ++y) {
            DrawPixel(img, x, y, c, blend);
        }
    }

    inline void DrawLine(Image &img, int32_t x1, int32_t y1, int32_t x2, int32_t y2, Color c, bool blend) {
        int32_t dx = std::abs(x2 - x1);
        int32_t dy = std::abs(y2 - y1);
        int32_t sx = (x1 < x2) ? 1 : -1;
        int32_t sy = (y1 < y2) ? 1 : -1;
        int32_t err = dx - dy;
        while (true) {
            DrawPixel(img, x1, y1, c, blend);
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
    }

    inline void DrawRectangle(Image &img, int32_t x, int32_t y, int32_t w, int32_t h, Color c, bool blend) {
        const int32_t x1 = x;
        const int32_t y1 = y;
        const int32_t x2 = x + w - 1;
        const int32_t y2 = y + h - 1;
        for (int32_t row = y1; row <= y2; ++row) {
            DrawHLine(img, x1, x2, row, c, blend);
        }
    }

    inline void DrawRectangleOutline(Image &img, int32_t x, int32_t y, int32_t w, int32_t h, Color c, bool blend) {
        const int32_t x1 = x;
        const int32_t y1 = y;
        const int32_t x2 = x + w - 1;
        const int32_t y2 = y + h - 1;
        DrawHLine(img, x1, x2, y1, c, blend);
        if (h > 1) {
            DrawHLine(img, x1, x2, y2, c, blend);
        }
        if (h > 2) {
            DrawVLine(img, y1 + 1, y2 - 1, x1, c, blend);
            if (w > 1) {
                DrawVLine(img, y1 + 1, y2 - 1, x2, c, blend);
            }
        }
    }

    inline void DrawCircle(Image &img, int32_t cx, int32_t cy, int32_t r, Color c, bool blend) {
        if (r <= 0) {
            DrawPixel(img, cx, cy, c, blend);
            return;
        }
        int32_t x = 0;
        int32_t y = r;
        int32_t d = 3 - 2 * r;
        auto plot8 = [&](int32_t px, int32_t py) {
            DrawPixel(img, cx + px, cy + py, c, blend);
            DrawPixel(img, cx - px, cy + py, c, blend);
            DrawPixel(img, cx + px, cy - py, c, blend);
            DrawPixel(img, cx - px, cy - py, c, blend);
            DrawPixel(img, cx + py, cy + px, c, blend);
            DrawPixel(img, cx - py, cy + px, c, blend);
            DrawPixel(img, cx + py, cy - px, c, blend);
            DrawPixel(img, cx - py, cy - px, c, blend);
        };
        while (y >= x) {
            plot8(x, y);
            ++x;
            if (d > 0) {
                --y;
                d += 4 * (x - y) + 10;
            } else {
                d += 4 * x + 6;
            }
        }
    }

    inline void DrawCircleFilled(Image &img, int32_t cx, int32_t cy, int32_t r, Color c, bool blend) {
        if (r <= 0) {
            DrawPixel(img, cx, cy, c, blend);
            return;
        }
        int32_t x = 0;
        int32_t y = r;
        int32_t d = 3 - 2 * r;
        while (y >= x) {
            DrawHLine(img, cx - y, cx + y, cy - x, c, blend);
            DrawHLine(img, cx - y, cx + y, cy + x, c, blend);
            DrawHLine(img, cx - x, cx + x, cy - y, c, blend);
            DrawHLine(img, cx - x, cx + x, cy + y, c, blend);
            ++x;
            if (d > 0) {
                --y;
                d += 4 * (x - y) + 10;
            } else {
                d += 4 * x + 6;
            }
        }
    }

    // Indexed (paletted) pixel helpers.  These operate on 8-bit GRAYSCALE images
    // and write raw palette indices.
    inline uint8_t ResolveColorIndex(uint32_t color, const std::vector<uint32_t> &palette) {
        if (palette.empty()) {
            return 0;
        }
        if (color < palette.size()) {
            return static_cast<uint8_t>(color);
        }
        // If a 32-bit ARGB value is supplied, find the closest palette entry.
        const int32_t r = static_cast<int32_t>((color >> 16) & 0xFF);
        const int32_t g = static_cast<int32_t>((color >> 8) & 0xFF);
        const int32_t b = static_cast<int32_t>(color & 0xFF);
        uint32_t best = 0;
        int64_t bestDist = std::numeric_limits<int64_t>::max();
        for (std::size_t i = 0; i < palette.size(); ++i) {
            const uint32_t p = palette[i];
            const int64_t dr = static_cast<int64_t>(r) - static_cast<int64_t>((p >> 16) & 0xFF);
            const int64_t dg = static_cast<int64_t>(g) - static_cast<int64_t>((p >> 8) & 0xFF);
            const int64_t db = static_cast<int64_t>(b) - static_cast<int64_t>(p & 0xFF);
            const int64_t dist = dr * dr + dg * dg + db * db;
            if (dist < bestDist) {
                bestDist = dist;
                best = static_cast<uint32_t>(i);
            }
        }
        return static_cast<uint8_t>(best);
    }

    inline void DrawPixel(Image &img, int32_t x, int32_t y, uint8_t index) {
        if (x < 0 || y < 0 || x >= img.width || y >= img.height || img.data == nullptr) {
            return;
        }
        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            static_cast<uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)] = index;
        }
    }

    inline void DrawHLine(Image &img, int32_t x1, int32_t x2, int32_t y, uint8_t index) {
        if (y < 0 || y >= img.height) {
            return;
        }
        if (x1 > x2) {
            std::swap(x1, x2);
        }
        if (x1 >= img.width || x2 < 0) {
            return;
        }
        if (x1 < 0) {
            x1 = 0;
        }
        if (x2 >= img.width) {
            x2 = img.width - 1;
        }
        for (int32_t x = x1; x <= x2; ++x) {
            DrawPixel(img, x, y, index);
        }
    }

    inline void DrawVLine(Image &img, int32_t y1, int32_t y2, int32_t x, uint8_t index) {
        if (x < 0 || x >= img.width) {
            return;
        }
        if (y1 > y2) {
            std::swap(y1, y2);
        }
        if (y1 >= img.height || y2 < 0) {
            return;
        }
        if (y1 < 0) {
            y1 = 0;
        }
        if (y2 >= img.height) {
            y2 = img.height - 1;
        }
        for (int32_t y = y1; y <= y2; ++y) {
            DrawPixel(img, x, y, index);
        }
    }

    inline void DrawLine(Image &img, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t index) {
        int32_t dx = std::abs(x2 - x1);
        int32_t dy = std::abs(y2 - y1);
        int32_t sx = (x1 < x2) ? 1 : -1;
        int32_t sy = (y1 < y2) ? 1 : -1;
        int32_t err = dx - dy;
        while (true) {
            DrawPixel(img, x1, y1, index);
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
    }

    inline void DrawRectangle(Image &img, int32_t x, int32_t y, int32_t w, int32_t h, uint8_t index) {
        const int32_t x1 = x;
        const int32_t y1 = y;
        const int32_t x2 = x + w - 1;
        const int32_t y2 = y + h - 1;
        for (int32_t row = y1; row <= y2; ++row) {
            DrawHLine(img, x1, x2, row, index);
        }
    }

    inline void DrawRectangleOutline(Image &img, int32_t x, int32_t y, int32_t w, int32_t h, uint8_t index) {
        const int32_t x1 = x;
        const int32_t y1 = y;
        const int32_t x2 = x + w - 1;
        const int32_t y2 = y + h - 1;
        DrawHLine(img, x1, x2, y1, index);
        if (h > 1) {
            DrawHLine(img, x1, x2, y2, index);
        }
        if (h > 2) {
            DrawVLine(img, y1 + 1, y2 - 1, x1, index);
            if (w > 1) {
                DrawVLine(img, y1 + 1, y2 - 1, x2, index);
            }
        }
    }

    inline void DrawCircle(Image &img, int32_t cx, int32_t cy, int32_t r, uint8_t index) {
        if (r <= 0) {
            DrawPixel(img, cx, cy, index);
            return;
        }
        int32_t x = 0;
        int32_t y = r;
        int32_t d = 3 - 2 * r;
        auto plot8 = [&](int32_t px, int32_t py) {
            DrawPixel(img, cx + px, cy + py, index);
            DrawPixel(img, cx - px, cy + py, index);
            DrawPixel(img, cx + px, cy - py, index);
            DrawPixel(img, cx - px, cy - py, index);
            DrawPixel(img, cx + py, cy + px, index);
            DrawPixel(img, cx - py, cy + px, index);
            DrawPixel(img, cx + py, cy - px, index);
            DrawPixel(img, cx - py, cy - px, index);
        };
        while (y >= x) {
            plot8(x, y);
            ++x;
            if (d > 0) {
                --y;
                d += 4 * (x - y) + 10;
            } else {
                d += 4 * x + 6;
            }
        }
    }

    inline void DrawCircleFilled(Image &img, int32_t cx, int32_t cy, int32_t r, uint8_t index) {
        if (r <= 0) {
            DrawPixel(img, cx, cy, index);
            return;
        }
        int32_t x = 0;
        int32_t y = r;
        int32_t d = 3 - 2 * r;
        while (y >= x) {
            DrawHLine(img, cx - y, cx + y, cy - x, index);
            DrawHLine(img, cx - y, cx + y, cy + x, index);
            DrawHLine(img, cx - x, cx + x, cy - y, index);
            DrawHLine(img, cx - x, cx + x, cy + y, index);
            ++x;
            if (d > 0) {
                --y;
                d += 4 * (x - y) + 10;
            } else {
                d += 4 * x + 6;
            }
        }
    }

    inline uint32_t PixelAt(const Image &img, int32_t x, int32_t y) {
        if (x < 0 || y < 0 || x >= img.width || y >= img.height || img.data == nullptr) {
            return 0;
        }
        if (img.format == PIXELFORMAT_UNCOMPRESSED_GRAYSCALE) {
            return static_cast<const uint8_t *>(img.data)[static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)];
        }
        if (img.format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
            return 0;
        }
        const uint8_t *p = static_cast<const uint8_t *>(img.data) + (static_cast<std::size_t>(y) * img.width + static_cast<std::size_t>(x)) * 4;
        uint32_t value = 0;
        std::memcpy(&value, p, sizeof(value));
        return value;
    }

} // namespace QBX
