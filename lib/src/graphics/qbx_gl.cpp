#include "qbx_gl.hpp"
#include "graphics/qbx_renderer.hpp"
#include "qbx_error.hpp"

#include "gl.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <unordered_map>
#include <vector>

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
    [[maybe_unused]] constexpr uint32_t cGlFrontAndBack = 0x0408;

    constexpr uint32_t cGlPoint = 0x1B00;
    constexpr uint32_t cGlLine = 0x1B01;
    [[maybe_unused]] constexpr uint32_t cGlFill = 0x1B02;

    constexpr uint32_t cGlColorBufferBit = 0x00004000;
    constexpr uint32_t cGlDepthBufferBit = 0x00000100;

    constexpr uint32_t cBlendEquationAdd = 0x8006;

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
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(it->second.id));
            glEnable(GL_TEXTURE_2D);
        } else {
            glBindTexture(GL_TEXTURE_2D, 0);
            glDisable(GL_TEXTURE_2D);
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

        void Accum(uint32_t op, float value) {
            if (!CheckInSubGl()) {
                return;
            }
            glAccum(static_cast<GLenum>(op), value);
        }

        void AlphaFunc(uint32_t func, float ref) {
            if (!CheckInSubGl()) {
                return;
            }
            glAlphaFunc(static_cast<GLenum>(func), ref);
        }

        void Begin(uint32_t mode) {
            if (!CheckInSubGl()) {
                return;
            }
            glBegin(static_cast<GLenum>(mode));
        }

        void BindTexture(uint32_t target, uint32_t texture) {
            if (!CheckInSubGl()) {
                return;
            }
            if (target == cGlTexture2d) {
                SetBoundTexture(texture);
            }
        }

        void BlendFunc(uint32_t sfactor, uint32_t dfactor) {
            if (!CheckInSubGl()) {
                return;
            }
            glBlendFunc(static_cast<GLenum>(sfactor), static_cast<GLenum>(dfactor));
            glBlendEquation(static_cast<GLenum>(cBlendEquationAdd));
        }

        void Clear(uint32_t mask) {
            if (!CheckInSubGl()) {
                return;
            }
            if ((mask & (cGlColorBufferBit | cGlDepthBufferBit)) != 0) {
                glClear(mask & (cGlColorBufferBit | cGlDepthBufferBit));
            }
        }

        void ClearColor(float r, float g, float b, float a) {
            if (!CheckInSubGl()) {
                return;
            }
            glClearColor(r, g, b, a);
        }

        void Color3f(float r, float g, float b) {
            if (!CheckInSubGl()) {
                return;
            }
            glColor3f(r, g, b);
        }

        void Color4f(float r, float g, float b, float a) {
            if (!CheckInSubGl()) {
                return;
            }
            glColor4f(r, g, b, a);
        }

        void Color4ub(uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
            if (!CheckInSubGl()) {
                return;
            }
            glColor4ub(r, g, b, a);
        }

        void CullFace(uint32_t mode) {
            if (!CheckInSubGl()) {
                return;
            }
            if (mode == cGlFront) {
                glCullFace(GL_FRONT);
            } else if (mode == cGlBack) {
                glCullFace(GL_BACK);
            } else {
                glCullFace(static_cast<GLenum>(mode));
            }
        }

        void DeleteTextures(int32_t n, uintptr_t textures) {
            if (!CheckInSubGl()) {
                return;
            }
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
            if (!CheckInSubGl()) {
                return;
            }
            glDepthMask(flag != 0 ? GL_TRUE : GL_FALSE);
        }

        void Disable(uint32_t cap) {
            if (!CheckInSubGl()) {
                return;
            }
            switch (cap) {
            case cGlBlend:
                glDisable(GL_BLEND);
                break;
            case cGlDepthTest:
                glDisable(GL_DEPTH_TEST);
                break;
            case cGlCullFace:
                glDisable(GL_CULL_FACE);
                break;
            case cGlScissorTest:
                glDisable(GL_SCISSOR_TEST);
                break;
            case cGlLineSmooth:
                glDisable(GL_LINE_SMOOTH);
                break;
            case cGlTexture2d:
                SetBoundTexture(0);
                break;
            case cGlAlphaTest:
                glDisable(GL_ALPHA_TEST);
                break;
            default:
                glDisable(static_cast<GLenum>(cap));
                break;
            }
        }

        void Enable(uint32_t cap) {
            if (!CheckInSubGl()) {
                return;
            }
            switch (cap) {
            case cGlBlend:
                glEnable(GL_BLEND);
                break;
            case cGlDepthTest:
                glEnable(GL_DEPTH_TEST);
                break;
            case cGlCullFace:
                glEnable(GL_CULL_FACE);
                break;
            case cGlScissorTest:
                glEnable(GL_SCISSOR_TEST);
                break;
            case cGlLineSmooth:
                glEnable(GL_LINE_SMOOTH);
                break;
            case cGlTexture2d:
                glEnable(GL_TEXTURE_2D);
                SetBoundTexture(g_boundTexture);
                break;
            case cGlAlphaTest:
                glEnable(GL_ALPHA_TEST);
                break;
            default:
                glEnable(static_cast<GLenum>(cap));
                break;
            }
        }

        void End() {
            if (!CheckInSubGl()) {
                return;
            }
            glEnd();
        }

        void Frustum(double left, double right, double bottom, double top, double znear, double zfar) {
            if (!CheckInSubGl()) {
                return;
            }
            glFrustum(left, right, bottom, top, znear, zfar);
        }

        void GenTextures(int32_t n, uintptr_t textures) {
            if (!CheckInSubGl()) {
                return;
            }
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
            if (!CheckInSubGl()) {
                return;
            }
            glLineWidth(width);
        }

        void LoadIdentity() {
            if (!CheckInSubGl()) {
                return;
            }
            glLoadIdentity();
        }

        void MatrixMode(uint32_t mode) {
            if (!CheckInSubGl()) {
                return;
            }
            glMatrixMode(static_cast<GLenum>(mode));
        }

        void Normal3f(float x, float y, float z) {
            if (!CheckInSubGl()) {
                return;
            }
            glNormal3f(x, y, z);
        }

        void Ortho(double left, double right, double bottom, double top, double znear, double zfar) {
            if (!CheckInSubGl()) {
                return;
            }
            glOrtho(left, right, bottom, top, znear, zfar);
        }

        void PointSize(float size) {
            if (!CheckInSubGl()) {
                return;
            }
            glPointSize(size);
        }

        void PolygonMode(uint32_t face, uint32_t mode) {
            if (!CheckInSubGl()) {
                return;
            }
            GLenum glFace = GL_FRONT_AND_BACK;
            if (face == cGlFront)
                glFace = GL_FRONT;
            else if (face == cGlBack)
                glFace = GL_BACK;

            GLenum glMode = GL_FILL;
            if (mode == cGlLine)
                glMode = GL_LINE;
            else if (mode == cGlPoint)
                glMode = GL_POINT;

            glPolygonMode(glFace, glMode);
        }

        void PopMatrix() {
            if (!CheckInSubGl()) {
                return;
            }
            glPopMatrix();
        }

        void PushMatrix() {
            if (!CheckInSubGl()) {
                return;
            }
            glPushMatrix();
        }

        void Rotatef(float angle, float x, float y, float z) {
            if (!CheckInSubGl()) {
                return;
            }
            glRotatef(angle, x, y, z);
        }

        void Scalef(float x, float y, float z) {
            if (!CheckInSubGl()) {
                return;
            }
            glScalef(x, y, z);
        }

        void Scissor(int32_t x, int32_t y, int32_t width, int32_t height) {
            if (!CheckInSubGl()) {
                return;
            }
            glScissor(x, y, width, height);
        }

        void TexCoord2f(float s, float t) {
            if (!CheckInSubGl()) {
                return;
            }
            glTexCoord2f(s, t);
        }

        void TexImage2D(uint32_t target, int32_t level, int32_t /*internalFormat*/, int32_t width, int32_t height, int32_t /*border*/, uint32_t format,
                        uint32_t type, uintptr_t pixels) {
            if (!CheckInSubGl()) {
                return;
            }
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
            std::vector<uint8_t> data(dstSize);
            const uint8_t *src = reinterpret_cast<const uint8_t *>(pixels);
            uint8_t *dst = data.data();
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
                std::memcpy(data.data(), src, dstSize);
            }
            if (it->second.id != 0) {
                Renderer::UnloadTexture(it->second.id);
            }
            it->second.id = Renderer::LoadTextureFromData(width, height, data.data(), PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            it->second.width = width;
            it->second.height = height;
            it->second.mipmaps = 1;
            it->second.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            if (it->second.id != 0) {
                SetBoundTexture(g_boundTexture);
            }
        }

        void TexParameterf(uint32_t target, uint32_t pname, float param) {
            if (!CheckInSubGl()) {
                return;
            }
            if (target != cGlTexture2d) {
                return;
            }
            auto it = g_textures.find(g_boundTexture);
            if (it == g_textures.end() || it->second.id == 0) {
                return;
            }
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(it->second.id));
            glTexParameterf(GL_TEXTURE_2D, static_cast<GLenum>(pname), param);
        }

        void TexParameteri(uint32_t target, uint32_t pname, int32_t param) {
            if (!CheckInSubGl()) {
                return;
            }
            if (target != cGlTexture2d) {
                return;
            }
            auto it = g_textures.find(g_boundTexture);
            if (it == g_textures.end() || it->second.id == 0) {
                return;
            }
            glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(it->second.id));
            glTexParameteri(GL_TEXTURE_2D, static_cast<GLenum>(pname), param);
        }

        void Translatef(float x, float y, float z) {
            if (!CheckInSubGl()) {
                return;
            }
            glTranslatef(x, y, z);
        }

        void Vertex2f(float x, float y) {
            if (!CheckInSubGl()) {
                return;
            }
            glVertex2f(x, y);
        }

        void Vertex2i(int32_t x, int32_t y) {
            if (!CheckInSubGl()) {
                return;
            }
            glVertex2i(x, y);
        }

        void Vertex3f(float x, float y, float z) {
            if (!CheckInSubGl()) {
                return;
            }
            glVertex3f(x, y, z);
        }

        void Viewport(int32_t x, int32_t y, int32_t width, int32_t height) {
            if (!CheckInSubGl()) {
                return;
            }
            glViewport(x, y, width, height);
        }

        void Perspective(double fovy, double aspect, double zNear, double zFar) {
            GluPerspective(fovy, aspect, zNear, zFar);
        }

        void Materialfv(uint32_t face, uint32_t pname, uintptr_t params) {
            if (!CheckInSubGl())
                return;
            glMaterialfv(static_cast<GLenum>(face), static_cast<GLenum>(pname), reinterpret_cast<const GLfloat *>(params));
        }

        void Normal3d(double nx, double ny, double nz) {
            if (!CheckInSubGl())
                return;
            glNormal3d(nx, ny, nz);
        }

        void Lightfv(uint32_t light, uint32_t pname, uintptr_t params) {
            if (!CheckInSubGl())
                return;
            glLightfv(static_cast<GLenum>(light), static_cast<GLenum>(pname), reinterpret_cast<const GLfloat *>(params));
        }

        void DisableClientState(uint32_t array) {
            if (!CheckInSubGl())
                return;
            glDisableClientState(static_cast<GLenum>(array));
        }

        void NewList(uint32_t list, uint32_t mode) {
            if (!CheckInSubGl())
                return;
            glNewList(static_cast<GLuint>(list), static_cast<GLenum>(mode));
        }

        void EndList() {
            if (!CheckInSubGl())
                return;
            glEndList();
        }

        void CallList(uint32_t list) {
            if (!CheckInSubGl())
                return;
            glCallList(static_cast<GLuint>(list));
        }

        void PixelStorei(uint32_t pname, int32_t param) {
            if (!CheckInSubGl())
                return;
            glPixelStorei(static_cast<GLenum>(pname), static_cast<GLint>(param));
        }

        void EnableClientState(uint32_t array) {
            if (!CheckInSubGl())
                return;
            glEnableClientState(static_cast<GLenum>(array));
        }

        void TexCoordPointer(int32_t size, uint32_t type, int32_t stride, uintptr_t pointer) {
            if (!CheckInSubGl())
                return;
            glTexCoordPointer(static_cast<GLint>(size), static_cast<GLenum>(type), static_cast<GLsizei>(stride), reinterpret_cast<const GLvoid *>(pointer));
        }

        void VertexPointer(int32_t size, uint32_t type, int32_t stride, uintptr_t pointer) {
            if (!CheckInSubGl())
                return;
            glVertexPointer(static_cast<GLint>(size), static_cast<GLenum>(type), static_cast<GLsizei>(stride), reinterpret_cast<const GLvoid *>(pointer));
        }

        void DrawArrays(uint32_t mode, int32_t first, int32_t count) {
            if (!CheckInSubGl())
                return;
            glDrawArrays(static_cast<GLenum>(mode), static_cast<GLint>(first), static_cast<GLsizei>(count));
        }

        void DepthFunc(uint32_t func) {
            if (!CheckInSubGl())
                return;
            glDepthFunc(static_cast<GLenum>(func));
        }

        void ShadeModel(uint32_t mode) {
            if (!CheckInSubGl())
                return;
            glShadeModel(static_cast<GLenum>(mode));
        }

        void ColorMaterial(uint32_t face, uint32_t mode) {
            if (!CheckInSubGl())
                return;
            glColorMaterial(static_cast<GLenum>(face), static_cast<GLenum>(mode));
        }

        void Lightf(uint32_t light, uint32_t pname, float param) {
            if (!CheckInSubGl())
                return;
            glLightf(static_cast<GLenum>(light), static_cast<GLenum>(pname), static_cast<GLfloat>(param));
        }

        uint8_t AreTexturesResident(int32_t n, uintptr_t textures, uintptr_t residences) {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<uint8_t>(glAreTexturesResident(n, reinterpret_cast<const GLuint *>(textures), reinterpret_cast<GLboolean *>(residences)));
        }

        uint32_t GenLists(int32_t range) {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<uint32_t>(glGenLists(range));
        }

        uint32_t GetError() {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<uint32_t>(glGetError());
        }

        DString GetString(uint32_t name) {
            if (!CheckInSubGl()) {
                return DString();
            }
            const GLubyte *str = glGetString(static_cast<GLenum>(name));
            return str ? DString(reinterpret_cast<const char *>(str)) : DString();
        }

        uint8_t IsEnabled(uint32_t cap) {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<uint8_t>(glIsEnabled(static_cast<GLenum>(cap)));
        }

        uint8_t IsList(uint32_t list) {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<uint8_t>(glIsList(list));
        }

        uint8_t IsTexture(uint32_t texture) {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<uint8_t>(glIsTexture(texture));
        }

        int32_t RenderMode(uint32_t mode) {
            if (!CheckInSubGl()) {
                return 0;
            }
            return static_cast<int32_t>(glRenderMode(static_cast<GLenum>(mode)));
        }

    } // namespace Gl

} // namespace QBX
