#include "qbx_renderer.hpp"
#include "../window/qbx_window.hpp"

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <vector>

namespace QBX {
namespace Renderer {

    namespace {

        int g_frameWidth = 0;
        int g_frameHeight = 0;

        struct ScopedColor {
            uint8_t r = 0;
            uint8_t g = 0;
            uint8_t b = 0;
            uint8_t a = 0;
        };

        ScopedColor DecodeColor(uint32_t color) {
            return {
                ColorRed(color),
                ColorGreen(color),
                ColorBlue(color),
                ColorAlpha(color),
            };
        }

        // QBX Image data is BGRA in memory, but rlLoadTexture treats R8G8B8A8 as
        // GL_RGBA.  Convert a single 32-bit pixel from BGRA to RGBA.
        inline uint32_t BgraToRgba(uint32_t pixel) {
            const uint32_t a = pixel & 0xFF000000u;
            const uint32_t r = pixel & 0x00FF0000u;
            const uint32_t g = pixel & 0x0000FF00u;
            const uint32_t b = pixel & 0x000000FFu;
            return a | (b << 16) | g | (r >> 16);
        }

        std::vector<uint8_t> ConvertRgbaData(const void *data, int width, int height) {
            const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
            const uint32_t *src = static_cast<const uint32_t *>(data);
            std::vector<uint32_t> tmp(count);
            for (std::size_t i = 0; i < count; ++i) {
                tmp[i] = BgraToRgba(src[i]);
            }
            std::vector<uint8_t> out(count * sizeof(uint32_t));
            std::memcpy(out.data(), tmp.data(), out.size());
            return out;
        }

        const void *PrepareUploadData(const void *data, int width, int height, int32_t format, std::vector<uint8_t> &storage) {
            if (format != PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                return data;
            }
            storage = ConvertRgbaData(data, width, height);
            return storage.data();
        }

        // Reproduce Raylib's DrawTexturePro vertex/UV layout using rlgl immediate
        // mode calls.  source may have negative width/height for flipping.
        void DrawTextureProInternal(uint32_t textureId, float texWidth, float texHeight,
                                    const float srcRect[4], const float dstRect[4],
                                    uint32_t color) {
            float srcX = srcRect[0];
            float srcY = srcRect[1];
            float srcW = srcRect[2];
            float srcH = srcRect[3];

            bool flipX = false;
            if (srcW < 0.0f) {
                flipX = true;
                srcW = -srcW;
            }
            if (srcH < 0.0f) {
                srcY -= srcH; // srcH is negative: moves srcY to the bottom edge.
            }

            float dstX = dstRect[0];
            float dstY = dstRect[1];
            float dstW = dstRect[2];
            float dstH = dstRect[3];
            if (dstW < 0.0f) {
                dstW = -dstW;
            }
            if (dstH < 0.0f) {
                dstH = -dstH;
            }

            float u0 = srcX / texWidth;
            float u1 = (srcX + srcW) / texWidth;
            float v0 = srcY / texHeight;
            float v1 = (srcY + srcH) / texHeight;

            float x0 = dstX;
            float y0 = dstY;
            float x1 = dstX + dstW;
            float y1 = dstY + dstH;

            ScopedColor c = DecodeColor(color);

            rlSetTexture(textureId);
            rlBegin(RL_QUADS);

            rlColor4ub(c.r, c.g, c.b, c.a);

            // Top-left.
            rlTexCoord2f(flipX ? u1 : u0, v0);
            rlVertex2f(x0, y0);

            // Bottom-left.
            rlTexCoord2f(flipX ? u1 : u0, v1);
            rlVertex2f(x0, y1);

            // Bottom-right.
            rlTexCoord2f(flipX ? u0 : u1, v1);
            rlVertex2f(x1, y1);

            // Top-right.
            rlTexCoord2f(flipX ? u0 : u1, v0);
            rlVertex2f(x1, y0);

            rlEnd();
            rlSetTexture(0);
        }

    } // namespace

    void Init(int width, int height) {
        g_frameWidth = width;
        g_frameHeight = height;
        rlLoadExtensions(reinterpret_cast<void *>(Window::GetProcAddress));
        rlglInit(width, height);
    }

    void Shutdown() {
        rlglClose();
    }

    int FrameWidth() {
        return g_frameWidth;
    }

    int FrameHeight() {
        return g_frameHeight;
    }

    void SetViewport(int width, int height) {
        g_frameWidth = width;
        g_frameHeight = height;
        rlViewport(0, 0, width, height);
        rlMatrixMode(RL_PROJECTION);
        rlLoadIdentity();
        rlOrtho(0.0, static_cast<double>(width), static_cast<double>(height), 0.0, -1.0, 1.0);
        rlMatrixMode(RL_MODELVIEW);
        rlLoadIdentity();
    }

    void Clear(uint32_t color) {
        ScopedColor c = DecodeColor(color);
        rlClearColor(c.r, c.g, c.b, c.a);
        rlClearScreenBuffers();
    }

    void BeginFrame() {
        rlDrawRenderBatchActive();
        SetViewport(g_frameWidth, g_frameHeight);
        rlClearColor(0, 0, 0, 0);
        rlClearScreenBuffers();
        rlDisableDepthTest();
        rlDisableBackfaceCulling();
    }

    void EndFrame() {
        rlDrawRenderBatchActive();
        rlDisableScissorTest();
    }

    void DrawTexture(uint32_t textureId, int textureWidth, int textureHeight,
                     const float srcRect[4], float x, float y, uint32_t tint) {
        float dstRect[4] = {x, y, srcRect[2], srcRect[3]};
        if (dstRect[2] < 0.0f) {
            dstRect[2] = -dstRect[2];
        }
        if (dstRect[3] < 0.0f) {
            dstRect[3] = -dstRect[3];
        }
        DrawTextureProInternal(textureId, static_cast<float>(textureWidth), static_cast<float>(textureHeight),
                              srcRect, dstRect, tint);
    }

    void DrawRectangle(int x, int y, int w, int h, uint32_t color) {
        if (w <= 0 || h <= 0) {
            return;
        }
        ScopedColor c = DecodeColor(color);

        rlSetTexture(0);
        rlBegin(RL_QUADS);

        rlColor4ub(c.r, c.g, c.b, c.a);

        float x0 = static_cast<float>(x);
        float y0 = static_cast<float>(y);
        float x1 = x0 + static_cast<float>(w);
        float y1 = y0 + static_cast<float>(h);

        rlVertex2f(x0, y0);
        rlVertex2f(x0, y1);
        rlVertex2f(x1, y1);
        rlVertex2f(x1, y0);

        rlEnd();
    }

    void DrawTextCodepoint(const ::Font &font, int codepoint, float x, float y, float size, uint32_t color) {
        if (font.texture.id == 0 || font.glyphs == nullptr || font.recs == nullptr || font.baseSize <= 0) {
            return;
        }

        int index = codepoint;
        if (index < 0 || index >= font.glyphCount) {
            index = '?';
            if (index < 0 || index >= font.glyphCount) {
                return;
            }
        }

        const float scale = size / static_cast<float>(font.baseSize);
        const float pad = static_cast<float>(font.glyphPadding) * scale;

        const float dstX = x + static_cast<float>(font.glyphs[index].offsetX) * scale - pad;
        const float dstY = y + static_cast<float>(font.glyphs[index].offsetY) * scale - pad;
        const float dstW = (font.recs[index].width + 2.0f * static_cast<float>(font.glyphPadding)) * scale;
        const float dstH = (font.recs[index].height + 2.0f * static_cast<float>(font.glyphPadding)) * scale;

        const float srcX = font.recs[index].x - static_cast<float>(font.glyphPadding);
        const float srcY = font.recs[index].y - static_cast<float>(font.glyphPadding);
        const float srcW = font.recs[index].width + 2.0f * static_cast<float>(font.glyphPadding);
        const float srcH = font.recs[index].height + 2.0f * static_cast<float>(font.glyphPadding);

        float srcRect[4] = {srcX, srcY, srcW, srcH};
        float dstRect[4] = {dstX, dstY, dstW, dstH};
        DrawTextureProInternal(font.texture.id, static_cast<float>(font.texture.width), static_cast<float>(font.texture.height),
                              srcRect, dstRect, color);
    }

    uint32_t LoadTextureFromImage(const ::Image &img) {
        return LoadTextureFromData(img.width, img.height, img.data, img.format);
    }

    uint32_t LoadTextureFromData(int width, int height, const void *data, int32_t format) {
        if (width <= 0 || height <= 0 || data == nullptr) {
            return 0;
        }
        std::vector<uint8_t> storage;
        const void *upload = PrepareUploadData(data, width, height, format, storage);
        return rlLoadTexture(upload, width, height, format, 1);
    }

    void UpdateTexture(uint32_t id, int x, int y, int width, int height, const void *data, int32_t format) {
        if (id == 0 || width <= 0 || height <= 0 || data == nullptr) {
            return;
        }
        std::vector<uint8_t> storage;
        const void *upload = PrepareUploadData(data, width, height, format, storage);
        rlUpdateTexture(id, x, y, width, height, format, upload);
    }

    void UnloadTexture(uint32_t id) {
        if (id != 0) {
            rlUnloadTexture(id);
        }
    }

    RenderTexture LoadRenderTexture(int width, int height) {
        RenderTexture rt{};
        if (width <= 0 || height <= 0) {
            return rt;
        }

        rt.id = rlLoadFramebuffer();
        rt.texture = rlLoadTexture(nullptr, width, height, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8, 1);
        rt.width = width;
        rt.height = height;

        if (rt.id == 0 || rt.texture == 0) {
            UnloadRenderTexture(rt);
            return RenderTexture{};
        }

        rlFramebufferAttach(rt.id, rt.texture, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);

        if (!rlFramebufferComplete(rt.id)) {
            UnloadRenderTexture(rt);
            return RenderTexture{};
        }

        return rt;
    }

    void UnloadRenderTexture(const RenderTexture &rt) {
        if (rt.texture != 0) {
            rlUnloadTexture(rt.texture);
        }
        if (rt.id != 0) {
            rlUnloadFramebuffer(rt.id);
        }
    }

    void BeginTextureMode(const RenderTexture &rt) {
        if (rt.id == 0) {
            return;
        }
        rlEnableFramebuffer(rt.id);
        SetViewport(rt.width, rt.height);
        rlDisableDepthTest();
        rlDisableBackfaceCulling();
        rlClearColor(0, 0, 0, 0);
        rlClearScreenBuffers();
    }

    void EndTextureMode() {
        rlDrawRenderBatchActive();
        rlDisableFramebuffer();
    }

} // namespace Renderer
} // namespace QBX
