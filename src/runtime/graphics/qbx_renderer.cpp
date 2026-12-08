// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_renderer.hpp"
#include "gl.h"

#include <cstdint>
#include <cstring>
#include <limits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace QBX {
    namespace Renderer {

        namespace {

            int g_frameWidth = 0;
            int g_frameHeight = 0;
            int g_vpX = 0;
            int g_vpY = 0;
            int g_vpW = 0;
            int g_vpH = 0;
            bool g_hasCustomViewport = false;
            std::unordered_map<uint32_t, std::pair<int, int>> g_npotStorageSizes;

            bool SupportsNpotTextures() {
                return GLAD_GL_VERSION_2_0 != 0 || GLAD_GL_ARB_texture_non_power_of_two != 0;
            }

            int NextPow2(int v) {
                int p = 1;
                constexpr int kHalfMax = std::numeric_limits<int>::max() >> 1;
                while (p < v && p <= kHalfMax) {
                    p <<= 1;
                }
                return (p < v) ? v : p;
            }

            std::size_t BytesPerPixel(int32_t format) {
                switch (format) {
                case PIXELFORMAT_UNCOMPRESSED_GRAYSCALE:
                    return 1;
                case PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA:
                    return 2;
                case PIXELFORMAT_UNCOMPRESSED_R8G8B8:
                    return 3;
                case PIXELFORMAT_UNCOMPRESSED_R8G8B8A8:
                default:
                    return 4;
                }
            }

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

            // QBX Image data is BGRA in memory, but OpenGL's GL_RGBA expects
            // red-first bytes.  Convert a single 32-bit pixel from BGRA to RGBA.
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

            std::vector<uint8_t> ConvertBgrToRgbData(const void *data, int width, int height) {
                const std::size_t count = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
                const uint8_t *src = static_cast<const uint8_t *>(data);
                std::vector<uint8_t> out(count * 3u);
                for (std::size_t i = 0; i < count; ++i) {
                    out[i * 3u + 0] = src[i * 3u + 2];
                    out[i * 3u + 1] = src[i * 3u + 1];
                    out[i * 3u + 2] = src[i * 3u + 0];
                }
                return out;
            }

            const void *PrepareUploadData(const void *data, int width, int height, int32_t format, std::vector<uint8_t> &storage) {
                if (data == nullptr) {
                    return nullptr;
                }
                if (format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8) {
                    storage = ConvertRgbaData(data, width, height);
                    return storage.data();
                }
                if (format == PIXELFORMAT_UNCOMPRESSED_R8G8B8 && GLAD_GL_VERSION_1_2 == 0 && GLAD_GL_EXT_bgra == 0) {
                    storage = ConvertBgrToRgbData(data, width, height);
                    return storage.data();
                }
                return data;
            }

            struct PixelFormatGl {
                GLint internalFormat = GL_RGBA;
                GLenum format = GL_RGBA;
                GLenum type = GL_UNSIGNED_BYTE;
            };

            PixelFormatGl ToGlFormat(int32_t format) {
                PixelFormatGl result;
                switch (format) {
                case PIXELFORMAT_UNCOMPRESSED_GRAYSCALE:
                    result.internalFormat = GL_LUMINANCE;
                    result.format = GL_LUMINANCE;
                    break;
                case PIXELFORMAT_UNCOMPRESSED_GRAY_ALPHA:
                    result.internalFormat = GL_LUMINANCE_ALPHA;
                    result.format = GL_LUMINANCE_ALPHA;
                    break;
                case PIXELFORMAT_UNCOMPRESSED_R8G8B8:
                    // QBX R8G8B8 images store bytes as BGR; fall back to RGB if BGR is unavailable.
                    result.internalFormat = GL_RGB;
                    result.format = (GLAD_GL_VERSION_1_2 != 0 || GLAD_GL_EXT_bgra != 0) ? GL_BGR : GL_RGB;
                    break;
                case PIXELFORMAT_UNCOMPRESSED_R8G8B8A8:
                default:
                    result.internalFormat = GL_RGBA;
                    result.format = GL_RGBA;
                    break;
                }
                return result;
            }

            void SetTextureParameters() {
                const GLint wrapMode = GLAD_GL_VERSION_1_2 ? GL_CLAMP_TO_EDGE : GL_CLAMP;
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            }

            // Draw a texture quad using immediate-mode OpenGL.  source may have
            // negative width/height for flipping.
            void DrawTextureProInternal(uint32_t textureId, float texWidth, float texHeight, const float srcRect[4], const float dstRect[4], uint32_t color) {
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

                if (auto it = g_npotStorageSizes.find(textureId); it != g_npotStorageSizes.end()) {
                    texWidth = static_cast<float>(it->second.first);
                    texHeight = static_cast<float>(it->second.second);
                }
                if (texWidth <= 0.0f || texHeight <= 0.0f) {
                    return;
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

                glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(textureId));
                glEnable(GL_TEXTURE_2D);

                glColor4ub(c.r, c.g, c.b, c.a);
                glBegin(GL_QUADS);

                // Top-left.
                glTexCoord2f(flipX ? u1 : u0, v0);
                glVertex2f(x0, y0);

                // Bottom-left.
                glTexCoord2f(flipX ? u1 : u0, v1);
                glVertex2f(x0, y1);

                // Bottom-right.
                glTexCoord2f(flipX ? u0 : u1, v1);
                glVertex2f(x1, y1);

                // Top-right.
                glTexCoord2f(flipX ? u0 : u1, v0);
                glVertex2f(x1, y0);

                glEnd();

                glBindTexture(GL_TEXTURE_2D, 0);
                glDisable(GL_TEXTURE_2D);
            }

        } // namespace

        void Init(int width, int height) {
            g_frameWidth = width;
            g_frameHeight = height;
            gladLoaderLoadGL();

            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

            SetViewport(width, height);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }

        void Shutdown() {
            // OpenGL context is destroyed with the window; clear any cached NPOT dimensions.
            g_npotStorageSizes.clear();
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
            g_vpX = 0;
            g_vpY = 0;
            g_vpW = width;
            g_vpH = height;
            g_hasCustomViewport = false;
            glViewport(0, 0, width, height);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glOrtho(0.0, static_cast<double>(width), static_cast<double>(height), 0.0, -1.0, 1.0);
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
        }

        void SetViewportRect(int vpX, int vpY, int vpW, int vpH, int virtW, int virtH) {
            g_frameWidth = virtW;
            g_frameHeight = virtH;
            g_vpX = vpX;
            g_vpY = vpY;
            g_vpW = vpW;
            g_vpH = vpH;
            g_hasCustomViewport = true;
            glViewport(vpX, vpY, vpW, vpH);
            glMatrixMode(GL_PROJECTION);
            glLoadIdentity();
            glOrtho(0.0, static_cast<double>(virtW), static_cast<double>(virtH), 0.0, -1.0, 1.0);
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
        }

        void Clear(uint32_t color) {
            ScopedColor c = DecodeColor(color);
            glClearColor(static_cast<GLfloat>(c.r) / 255.0f, static_cast<GLfloat>(c.g) / 255.0f, static_cast<GLfloat>(c.b) / 255.0f,
                         static_cast<GLfloat>(c.a) / 255.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }

        void Restore2DState() {
            glMatrixMode(GL_TEXTURE);
            glLoadIdentity();
            if (g_hasCustomViewport) {
                SetViewportRect(g_vpX, g_vpY, g_vpW, g_vpH, g_frameWidth, g_frameHeight);
            } else {
                SetViewport(g_frameWidth, g_frameHeight);
            }
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);
            glDisable(GL_LIGHTING);
            glDisable(GL_FOG);
            glDisable(GL_ALPHA_TEST);
            glDisable(GL_SCISSOR_TEST);
            glDisable(GL_STENCIL_TEST);
            glDisable(GL_COLOR_LOGIC_OP);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthMask(GL_TRUE);
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }

        void BeginFrame() {
            glFlush();
            Restore2DState();
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }

        void EndFrame() {
            glFlush();
            glDisable(GL_SCISSOR_TEST);
        }

        void DrawTexture(uint32_t textureId, int textureWidth, int textureHeight, const float srcRect[4], float x, float y, uint32_t tint) {
            float dstRect[4] = {x, y, srcRect[2], srcRect[3]};
            if (dstRect[2] < 0.0f) {
                dstRect[2] = -dstRect[2];
            }
            if (dstRect[3] < 0.0f) {
                dstRect[3] = -dstRect[3];
            }
            DrawTextureProInternal(textureId, static_cast<float>(textureWidth), static_cast<float>(textureHeight), srcRect, dstRect, tint);
        }

        void DrawTextureScaled(uint32_t textureId, int textureWidth, int textureHeight, const float srcRect[4], const float dstRect[4], uint32_t tint) {
            DrawTextureProInternal(textureId, static_cast<float>(textureWidth), static_cast<float>(textureHeight), srcRect, dstRect, tint);
        }

        void DrawRectangle(int x, int y, int w, int h, uint32_t color) {
            if (w <= 0 || h <= 0) {
                return;
            }
            ScopedColor c = DecodeColor(color);

            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);

            glColor4ub(c.r, c.g, c.b, c.a);
            glBegin(GL_QUADS);

            float x0 = static_cast<float>(x);
            float y0 = static_cast<float>(y);
            float x1 = x0 + static_cast<float>(w);
            float y1 = y0 + static_cast<float>(h);

            glVertex2f(x0, y0);
            glVertex2f(x0, y1);
            glVertex2f(x1, y1);
            glVertex2f(x1, y0);

            glEnd();
        }

        void DrawTextCodepoint(const ::RendererFont &font, int codepoint, float x, float y, float size, uint32_t color) {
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
            DrawTextureProInternal(font.texture.id, static_cast<float>(font.texture.width), static_cast<float>(font.texture.height), srcRect, dstRect, color);
        }

        uint32_t LoadTextureFromImage(const ::Image &img) {
            return LoadTextureFromData(img.width, img.height, img.data, img.format);
        }

        uint32_t LoadTextureFromData(int width, int height, const void *data, int32_t format) {
            if (width <= 0 || height <= 0) {
                return 0;
            }

            std::vector<uint8_t> storage;
            const void *upload = PrepareUploadData(data, width, height, format, storage);

            int texW = width;
            int texH = height;
            if (!SupportsNpotTextures()) {
                texW = NextPow2(width);
                texH = NextPow2(height);
            }

            GLuint id = 0;
            glGenTextures(1, &id);
            if (id == 0) {
                return 0;
            }

            glBindTexture(GL_TEXTURE_2D, id);

            const PixelFormatGl glFormat = ToGlFormat(format);
            if (texW != width || texH != height) {
                const std::size_t bpp = BytesPerPixel(format);
                std::vector<uint8_t> blank(static_cast<std::size_t>(texW) * static_cast<std::size_t>(texH) * bpp, 0);
                glTexImage2D(GL_TEXTURE_2D, 0, glFormat.internalFormat, texW, texH, 0, glFormat.format, glFormat.type, blank.data());
                if (upload != nullptr) {
                    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, glFormat.format, glFormat.type, upload);
                }
                g_npotStorageSizes[static_cast<uint32_t>(id)] = {texW, texH};
            } else {
                glTexImage2D(GL_TEXTURE_2D, 0, glFormat.internalFormat, width, height, 0, glFormat.format, glFormat.type, upload);
                g_npotStorageSizes.erase(static_cast<uint32_t>(id));
            }

            SetTextureParameters();

            glBindTexture(GL_TEXTURE_2D, 0);
            return static_cast<uint32_t>(id);
        }

        void UpdateTexture(uint32_t id, int x, int y, int width, int height, const void *data, int32_t format) {
            if (id == 0 || width <= 0 || height <= 0 || data == nullptr) {
                return;
            }

            std::vector<uint8_t> storage;
            const void *upload = PrepareUploadData(data, width, height, format, storage);

            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(id));

            const PixelFormatGl glFormat = ToGlFormat(format);
            glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height, glFormat.format, glFormat.type, upload);

            glBindTexture(GL_TEXTURE_2D, 0);
        }

        void SetTextureFilter(uint32_t id, bool smooth) {
            if (id == 0) {
                return;
            }
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(id));
            GLint filter = smooth ? GL_LINEAR : GL_NEAREST;
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        void UnloadTexture(uint32_t id) {
            if (id != 0) {
                g_npotStorageSizes.erase(id);
                GLuint glId = static_cast<GLuint>(id);
                glDeleteTextures(1, &glId);
            }
        }

        bool SupportsRenderTextures() {
            return glGenFramebuffers != nullptr && glBindFramebuffer != nullptr && glFramebufferTexture2D != nullptr && glCheckFramebufferStatus != nullptr &&
                   glDeleteFramebuffers != nullptr;
        }

        RenderTexture LoadRenderTexture(int width, int height) {
            RenderTexture rt{};
            if (width <= 0 || height <= 0 || !SupportsRenderTextures()) {
                return rt;
            }

            GLuint fbo = 0;
            glGenFramebuffers(1, &fbo);
            rt.id = static_cast<uint32_t>(fbo);
            rt.texture = LoadTextureFromData(width, height, nullptr, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            rt.width = width;
            rt.height = height;

            if (rt.id == 0 || rt.texture == 0) {
                UnloadRenderTexture(rt);
                return RenderTexture{};
            }

            glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, static_cast<GLuint>(rt.texture), 0);

            if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
                UnloadRenderTexture(rt);
                return RenderTexture{};
            }

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            return rt;
        }

        void UnloadRenderTexture(const RenderTexture &rt) {
            if (rt.texture != 0) {
                g_npotStorageSizes.erase(rt.texture);
                GLuint texId = static_cast<GLuint>(rt.texture);
                glDeleteTextures(1, &texId);
            }
            if (rt.id != 0 && glDeleteFramebuffers != nullptr) {
                GLuint fbo = static_cast<GLuint>(rt.id);
                glDeleteFramebuffers(1, &fbo);
            }
        }

        void BeginTextureMode(const RenderTexture &rt) {
            if (rt.id == 0 || glBindFramebuffer == nullptr) {
                return;
            }
            glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(rt.id));
            SetViewport(rt.width, rt.height);
            glDisable(GL_DEPTH_TEST);
            glDisable(GL_CULL_FACE);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        }

        void EndTextureMode() {
            glFlush();
            if (glBindFramebuffer != nullptr) {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
            }
        }

    } // namespace Renderer
} // namespace QBX
