#include "qbx_gl.hpp"
#include "qbx_error.hpp"
#include "graphics/qbx_renderer.hpp"

#include "../external/raylib/include/raylib.h"
#include "../external/raylib/include/raymath.h"
#include "../external/raylib/include/rlgl.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <unordered_map>

namespace {

    QBX::Gl::SubGlFn g_subGl = nullptr;
    int32_t g_inSubGl = 0;

    struct InSubGlGuard {
        InSubGlGuard() {
            ++g_inSubGl;
        }

        ~InSubGlGuard() {
            --g_inSubGl;
        }
    };

    // OpenGL constant values used for dispatch in this module.
    constexpr uint32_t cGlBlend = 0x0BE2;
    constexpr uint32_t cGlDepthTest = 0x0B71;
    constexpr uint32_t cGlCullFace = 0x0B44;
    constexpr uint32_t cGlScissorTest = 0x0C11;
    constexpr uint32_t cGlLineSmooth = 0x0B20;
    constexpr uint32_t cGlAlphaTest = 0x0BC0;
    constexpr uint32_t cGlTexture2d = 0x0DE1;

    constexpr uint32_t cGlFront = 0x0404;
    constexpr uint32_t cGlBack = 0x0405;
    constexpr uint32_t cGlFrontAndBack = 0x0408;

    constexpr uint32_t cGlPoint = 0x1B00;
    constexpr uint32_t cGlLine = 0x1E01;
    constexpr uint32_t cGlFill = 0x1B02;

    constexpr uint32_t cGlColorBufferBit = 0x00004000;
    constexpr uint32_t cGlDepthBufferBit = 0x00000100;

    constexpr int cBlendEquationAdd = 0x8006;

    // OpenGL texture object state.
    std::unordered_map<uint32_t, Texture2D> g_textures;
    uint32_t g_nextTextureName = 1;
    uint32_t g_boundTexture = 0;

    constexpr uint32_t cGlRgba = 0x1908;
    constexpr uint32_t cGlRgb = 0x1907;
    constexpr uint32_t cGlBgraExt = 0x80E1;
    constexpr uint32_t cGlUnsignedByte = 0x1401;

    void SetBoundTexture(uint32_t name) {
        g_boundTexture = name;
        auto it = g_textures.find(name);
        if (it != g_textures.end() && it->second.id != 0) {
            rlSetTexture(it->second.id);
        } else {
            rlSetTexture(0);
        }
    }

} // namespace

namespace QBX {
    namespace Gl {

        void RegisterSubGl(SubGlFn fn) {
            g_subGl = fn;
        }

        bool IsRegistered() {
            return g_subGl != nullptr;
        }

        void Render() {
            if (!g_subGl) {
                return;
            }
            InSubGlGuard guard;
            g_subGl();
        }

        bool InSubGl() {
            return g_inSubGl > 0;
        }

        bool CheckInSubGl() {
            if (!InSubGl()) {
                QBX::Error::Raise(QBX::Error::Code::GLCommandCalledOutsideOfSubGLsScope);
                return false;
            }
            return true;
        }

        void AlphaFunc(uint32_t /*func*/, float /*ref*/) {
            if (!CheckInSubGl()) { return; }
            // Fixed-function alpha test has no direct rlgl equivalent; rely on blending.
        }

        void Begin(uint32_t mode) {
            if (!CheckInSubGl()) { return; }
            rlBegin(static_cast<int>(mode));
        }

        void BindTexture(uint32_t target, uint32_t texture) {
            if (!CheckInSubGl()) { return; }
            if (target == cGlTexture2d) {
                SetBoundTexture(texture);
            }
        }

        void BlendFunc(uint32_t sfactor, uint32_t dfactor) {
            if (!CheckInSubGl()) { return; }
            rlSetBlendFactors(static_cast<int>(sfactor), static_cast<int>(dfactor), cBlendEquationAdd);
            rlSetBlendMode(RL_BLEND_CUSTOM);
        }

        void Clear(uint32_t mask) {
            if (!CheckInSubGl()) { return; }
            // Flush any batched geometry before clearing.
            rlDrawRenderBatchActive();
            if ((mask & (cGlColorBufferBit | cGlDepthBufferBit)) != 0) {
                rlClearScreenBuffers();
            }
        }

        void ClearColor(float r, float g, float b, float a) {
            if (!CheckInSubGl()) { return; }
            rlClearColor(static_cast<unsigned char>(r * 255.0f), static_cast<unsigned char>(g * 255.0f), static_cast<unsigned char>(b * 255.0f),
                         static_cast<unsigned char>(a * 255.0f));
        }

        void Color3f(float r, float g, float b) {
            if (!CheckInSubGl()) { return; }
            rlColor3f(r, g, b);
        }

        void Color4f(float r, float g, float b, float a) {
            if (!CheckInSubGl()) { return; }
            rlColor4f(r, g, b, a);
        }

        void Color4ub(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
            if (!CheckInSubGl()) { return; }
            rlColor4ub(r, g, b, a);
        }

        void CullFace(uint32_t mode) {
            if (!CheckInSubGl()) { return; }
            if (mode == cGlFront) {
                rlSetCullFace(RL_CULL_FACE_FRONT);
            } else {
                rlSetCullFace(RL_CULL_FACE_BACK);
            }
        }

        void DeleteTextures(int32_t n, intptr_t textures) {
            if (!CheckInSubGl()) { return; }
            if (n <= 0 || textures == 0) {
                return;
            }
            const uint32_t *ids = reinterpret_cast<const uint32_t *>(textures);
            for (int32_t i = 0; i < n; ++i) {
                uint32_t name = ids[i];
                auto it = g_textures.find(name);
                if (it == g_textures.end()) {
                    continue;
                }
                if (it->second.id != 0) {
                    Renderer::UnloadTexture(it->second.id);
                    if (g_boundTexture == name) {
                        SetBoundTexture(0);
                    }
                }
                g_textures.erase(it);
            }
        }

        void DepthMask(uint8_t flag) {
            if (!CheckInSubGl()) { return; }
            if (flag != 0) {
                rlEnableDepthMask();
            } else {
                rlDisableDepthMask();
            }
        }

        void Disable(uint32_t cap) {
            if (!CheckInSubGl()) { return; }
            switch (cap) {
            case cGlBlend:
                rlDisableColorBlend();
                break;
            case cGlDepthTest:
                rlDisableDepthTest();
                break;
            case cGlCullFace:
                rlDisableBackfaceCulling();
                break;
            case cGlScissorTest:
                rlDisableScissorTest();
                break;
            case cGlLineSmooth:
                rlDisableSmoothLines();
                break;
            case cGlTexture2d:
                rlSetTexture(0);
                break;
            case cGlAlphaTest:
                // No equivalent in shader-based pipelines.
                break;
            default:
                break;
            }
        }

        void Enable(uint32_t cap) {
            if (!CheckInSubGl()) { return; }
            switch (cap) {
            case cGlBlend:
                rlEnableColorBlend();
                break;
            case cGlDepthTest:
                rlEnableDepthTest();
                break;
            case cGlCullFace:
                rlEnableBackfaceCulling();
                break;
            case cGlScissorTest:
                rlEnableScissorTest();
                break;
            case cGlLineSmooth:
                rlEnableSmoothLines();
                break;
            case cGlTexture2d:
                // Texturing is controlled by the bound texture in rlgl.
                break;
            case cGlAlphaTest:
                // No equivalent in shader-based pipelines.
                break;
            default:
                break;
            }
        }

        void End() {
            if (!CheckInSubGl()) { return; }
            rlEnd();
        }

        void Frustum(double left, double right, double bottom, double top, double znear, double zfar) {
            if (!CheckInSubGl()) { return; }
            rlFrustum(left, right, bottom, top, znear, zfar);
        }

        void GenTextures(int32_t n, intptr_t textures) {
            if (!CheckInSubGl()) { return; }
            if (n <= 0 || textures == 0) {
                return;
            }
            uint32_t *out = reinterpret_cast<uint32_t *>(textures);
            for (int32_t i = 0; i < n; ++i) {
                uint32_t name = g_nextTextureName++;
                if (name == 0) {
                    name = g_nextTextureName++;
                }
                g_textures[name] = Texture2D{};
                out[i] = name;
            }
        }

        void LineWidth(float width) {
            if (!CheckInSubGl()) { return; }
            rlSetLineWidth(width);
        }

        void LoadIdentity() {
            if (!CheckInSubGl()) { return; }
            rlLoadIdentity();
        }

        void MatrixMode(uint32_t mode) {
            if (!CheckInSubGl()) { return; }
            rlMatrixMode(static_cast<int>(mode));
        }

        void Normal3f(float x, float y, float z) {
            if (!CheckInSubGl()) { return; }
            rlNormal3f(x, y, z);
        }

        void Ortho(double left, double right, double bottom, double top, double znear, double zfar) {
            if (!CheckInSubGl()) { return; }
            rlOrtho(left, right, bottom, top, znear, zfar);
        }

        void PointSize(float size) {
            if (!CheckInSubGl()) { return; }
            rlSetPointSize(size);
        }

        void PolygonMode(uint32_t /*face*/, uint32_t mode) {
            if (!CheckInSubGl()) { return; }
            if (mode == cGlLine) {
                rlEnableWireMode();
                rlDisablePointMode();
            } else if (mode == cGlPoint) {
                rlDisableWireMode();
                rlEnablePointMode();
            } else {
                rlDisableWireMode();
                rlDisablePointMode();
            }
        }

        void PopMatrix() {
            if (!CheckInSubGl()) { return; }
            rlPopMatrix();
        }

        void PushMatrix() {
            if (!CheckInSubGl()) { return; }
            rlPushMatrix();
        }

        void Rotatef(float angle, float x, float y, float z) {
            if (!CheckInSubGl()) { return; }
            rlRotatef(angle, x, y, z);
        }

        void Scalef(float x, float y, float z) {
            if (!CheckInSubGl()) { return; }
            rlScalef(x, y, z);
        }

        void Scissor(int32_t x, int32_t y, int32_t width, int32_t height) {
            if (!CheckInSubGl()) { return; }
            rlScissor(x, y, width, height);
        }

        void TexCoord2f(float s, float t) {
            if (!CheckInSubGl()) { return; }
            rlTexCoord2f(s, t);
        }

        void TexImage2D(uint32_t target, int32_t level, int32_t /*internalFormat*/, int32_t width, int32_t height, int32_t /*border*/,
                        uint32_t format, uint32_t type, intptr_t pixels) {
            if (!CheckInSubGl()) { return; }
            if (target != cGlTexture2d || level != 0 || width <= 0 || height <= 0 || pixels == 0 || type != cGlUnsignedByte) {
                return;
            }
            if (format != cGlRgba && format != cGlBgraExt && format != cGlRgb) {
                return;
            }
            auto it = g_textures.find(g_boundTexture);
            if (it == g_textures.end()) {
                return;
            }
            const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
            const std::size_t dstSize = pixelCount * 4;
            void *data = std::malloc(dstSize);
            if (data == nullptr) {
                return;
            }
            const uint8_t *src = reinterpret_cast<const uint8_t *>(pixels);
            uint8_t *dst = static_cast<uint8_t *>(data);
            if (format == cGlRgb) {
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    dst[i * 4 + 0] = src[i * 3 + 0];
                    dst[i * 4 + 1] = src[i * 3 + 1];
                    dst[i * 4 + 2] = src[i * 3 + 2];
                    dst[i * 4 + 3] = 255;
                }
            } else if (format == cGlBgraExt) {
                for (std::size_t i = 0; i < pixelCount; ++i) {
                    dst[i * 4 + 0] = src[i * 4 + 2];
                    dst[i * 4 + 1] = src[i * 4 + 1];
                    dst[i * 4 + 2] = src[i * 4 + 0];
                    dst[i * 4 + 3] = src[i * 4 + 3];
                }
            } else {
                std::memcpy(data, src, dstSize);
            }
            if (it->second.id != 0) {
                Renderer::UnloadTexture(it->second.id);
            }
            it->second.id = Renderer::LoadTextureFromData(width, height, data, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            it->second.width = width;
            it->second.height = height;
            it->second.mipmaps = 1;
            it->second.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            std::free(data);
            if (it->second.id != 0) {
                rlSetTexture(it->second.id);
            }
        }

        void TexParameterf(uint32_t target, uint32_t pname, float param) {
            if (!CheckInSubGl()) { return; }
            if (target != cGlTexture2d) {
                return;
            }
            auto it = g_textures.find(g_boundTexture);
            if (it == g_textures.end() || it->second.id == 0) {
                return;
            }
            rlTextureParameters(it->second.id, static_cast<int>(pname), static_cast<int>(param));
        }

        void TexParameteri(uint32_t target, uint32_t pname, int32_t param) {
            if (!CheckInSubGl()) { return; }
            if (target != cGlTexture2d) {
                return;
            }
            auto it = g_textures.find(g_boundTexture);
            if (it == g_textures.end() || it->second.id == 0) {
                return;
            }
            rlTextureParameters(it->second.id, static_cast<int>(pname), static_cast<int>(param));
        }

        void Translatef(float x, float y, float z) {
            if (!CheckInSubGl()) { return; }
            rlTranslatef(x, y, z);
        }

        void Vertex2f(float x, float y) {
            if (!CheckInSubGl()) { return; }
            rlVertex2f(x, y);
        }

        void Vertex2i(int32_t x, int32_t y) {
            if (!CheckInSubGl()) { return; }
            rlVertex2i(static_cast<int>(x), static_cast<int>(y));
        }

        void Vertex3f(float x, float y, float z) {
            if (!CheckInSubGl()) { return; }
            rlVertex3f(x, y, z);
        }

        void Viewport(int32_t x, int32_t y, int32_t width, int32_t height) {
            if (!CheckInSubGl()) { return; }
            rlViewport(x, y, width, height);
        }

        void Perspective(double fovy, double aspect, double zNear, double zFar) {
            if (!CheckInSubGl()) { return; }
            rlMatrixMode(RL_PROJECTION);
            rlLoadIdentity();
            rlSetMatrixProjection(
                MatrixPerspective(static_cast<float>(fovy) * DEG2RAD, static_cast<float>(aspect), static_cast<float>(zNear), static_cast<float>(zFar)));
        }

    } // namespace Gl
} // namespace QBX
