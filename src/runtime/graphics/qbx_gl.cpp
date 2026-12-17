// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_gl.hpp"
#include "diagnostics/qbx_error.hpp"

#include "gl.h"

#include <cstdint>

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

    [[nodiscard]] constexpr GLboolean ToGlBool(uint8_t flag) noexcept {
        return flag != 0 ? GL_TRUE : GL_FALSE;
    }

    template <typename Fn, typename... Args> inline void CallGl(Fn fn, Args... args) {
        if (!QBX::Gl::CheckInSubGl() || fn == nullptr) {
            return;
        }
        fn(args...);
    }

    template <typename Ret, typename Fn, typename... Args> inline Ret CallGlRet(Fn fn, Ret fallback, Args... args) {
        if (!QBX::Gl::CheckInSubGl() || fn == nullptr) {
            return fallback;
        }
        return static_cast<Ret>(fn(args...));
    }

    template <typename PtrT, typename Fn, typename... Args> inline void CallGlPtr(Fn fn, uintptr_t ptr, Args... args) {
        if (!QBX::Gl::CheckInSubGl() || fn == nullptr || ptr == 0) {
            return;
        }
        fn(args..., reinterpret_cast<PtrT>(ptr));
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

#define QBX_GL_S1(name, glFn, pT1, gT1)                                                                                                                        \
    void name(pT1 a) {                                                                                                                                         \
        CallGl(glFn, static_cast<gT1>(a));                                                                                                                     \
    }

#define QBX_GL_S2(name, glFn, pT1, gT1, pT2, gT2)                                                                                                              \
    void name(pT1 a, pT2 b) {                                                                                                                                  \
        CallGl(glFn, static_cast<gT1>(a), static_cast<gT2>(b));                                                                                                \
    }

#define QBX_GL_S3(name, glFn, pT1, gT1, pT2, gT2, pT3, gT3)                                                                                                    \
    void name(pT1 a, pT2 b, pT3 c) {                                                                                                                           \
        CallGl(glFn, static_cast<gT1>(a), static_cast<gT2>(b), static_cast<gT3>(c));                                                                           \
    }

#define QBX_GL_S4(name, glFn, pT1, gT1, pT2, gT2, pT3, gT3, pT4, gT4)                                                                                          \
    void name(pT1 a, pT2 b, pT3 c, pT4 d) {                                                                                                                    \
        CallGl(glFn, static_cast<gT1>(a), static_cast<gT2>(b), static_cast<gT3>(c), static_cast<gT4>(d));                                                      \
    }

#define QBX_GL_V1(name, glFn, ptrType)                                                                                                                         \
    void name(uintptr_t v) {                                                                                                                                   \
        CallGlPtr<ptrType>(glFn, v);                                                                                                                           \
    }

#define QBX_GL_V2(name, glFn, pT1, gT1, ptrType)                                                                                                               \
    void name(pT1 a, uintptr_t ptr) {                                                                                                                          \
        CallGlPtr<ptrType>(glFn, ptr, static_cast<gT1>(a));                                                                                                    \
    }

#define QBX_GL_V3(name, glFn, pT1, gT1, pT2, gT2, ptrType)                                                                                                     \
    void name(pT1 a, pT2 b, uintptr_t ptr) {                                                                                                                   \
        CallGlPtr<ptrType>(glFn, ptr, static_cast<gT1>(a), static_cast<gT2>(b));                                                                               \
    }

#define QBX_GL_V4(name, glFn, pT1, gT1, pT2, gT2, pT3, gT3, ptrType)                                                                                           \
    void name(pT1 a, pT2 b, pT3 c, uintptr_t ptr) {                                                                                                            \
        CallGlPtr<ptrType>(glFn, ptr, static_cast<gT1>(a), static_cast<gT2>(b), static_cast<gT3>(c));                                                          \
    }

        // ── Immediate-mode geometry & vertex attributes ───────────────────────────

        QBX_GL_S3(Color3b, glColor3b, int8_t, GLbyte, int8_t, GLbyte, int8_t, GLbyte)
        QBX_GL_V1(Color3bv, glColor3bv, const GLbyte *)
        QBX_GL_S3(Color3d, glColor3d, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(Color3dv, glColor3dv, const GLdouble *)
        QBX_GL_S3(Color3f, glColor3f, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(Color3fv, glColor3fv, const GLfloat *)
        QBX_GL_S3(Color3i, glColor3i, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(Color3iv, glColor3iv, const GLint *)
        QBX_GL_S3(Color3s, glColor3s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(Color3sv, glColor3sv, const GLshort *)
        QBX_GL_S3(Color3ub, glColor3ub, uint8_t, GLubyte, uint8_t, GLubyte, uint8_t, GLubyte)
        QBX_GL_V1(Color3ubv, glColor3ubv, const GLubyte *)
        QBX_GL_S3(Color3ui, glColor3ui, uint32_t, GLuint, uint32_t, GLuint, uint32_t, GLuint)
        QBX_GL_V1(Color3uiv, glColor3uiv, const GLuint *)
        QBX_GL_S3(Color3us, glColor3us, uint16_t, GLushort, uint16_t, GLushort, uint16_t, GLushort)
        QBX_GL_V1(Color3usv, glColor3usv, const GLushort *)

        QBX_GL_S4(Color4b, glColor4b, int8_t, GLbyte, int8_t, GLbyte, int8_t, GLbyte, int8_t, GLbyte)
        QBX_GL_V1(Color4bv, glColor4bv, const GLbyte *)
        QBX_GL_S4(Color4d, glColor4d, double, GLdouble, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(Color4dv, glColor4dv, const GLdouble *)
        QBX_GL_S4(Color4f, glColor4f, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(Color4fv, glColor4fv, const GLfloat *)
        QBX_GL_S4(Color4i, glColor4i, int32_t, GLint, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(Color4iv, glColor4iv, const GLint *)
        QBX_GL_S4(Color4s, glColor4s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(Color4sv, glColor4sv, const GLshort *)
        QBX_GL_S4(Color4ub, glColor4ub, uint8_t, GLubyte, uint8_t, GLubyte, uint8_t, GLubyte, uint8_t, GLubyte)
        QBX_GL_V1(Color4ubv, glColor4ubv, const GLubyte *)
        QBX_GL_S4(Color4ui, glColor4ui, uint32_t, GLuint, uint32_t, GLuint, uint32_t, GLuint, uint32_t, GLuint)
        QBX_GL_V1(Color4uiv, glColor4uiv, const GLuint *)
        QBX_GL_S4(Color4us, glColor4us, uint16_t, GLushort, uint16_t, GLushort, uint16_t, GLushort, uint16_t, GLushort)
        QBX_GL_V1(Color4usv, glColor4usv, const GLushort *)

        QBX_GL_S3(Normal3b, glNormal3b, int8_t, GLbyte, int8_t, GLbyte, int8_t, GLbyte)
        QBX_GL_V1(Normal3bv, glNormal3bv, const GLbyte *)
        QBX_GL_S3(Normal3d, glNormal3d, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(Normal3dv, glNormal3dv, const GLdouble *)
        QBX_GL_S3(Normal3f, glNormal3f, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(Normal3fv, glNormal3fv, const GLfloat *)
        QBX_GL_S3(Normal3i, glNormal3i, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(Normal3iv, glNormal3iv, const GLint *)
        QBX_GL_S3(Normal3s, glNormal3s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(Normal3sv, glNormal3sv, const GLshort *)

        QBX_GL_S1(TexCoord1d, glTexCoord1d, double, GLdouble)
        QBX_GL_V1(TexCoord1dv, glTexCoord1dv, const GLdouble *)
        QBX_GL_S1(TexCoord1f, glTexCoord1f, float, GLfloat)
        QBX_GL_V1(TexCoord1fv, glTexCoord1fv, const GLfloat *)
        QBX_GL_S1(TexCoord1i, glTexCoord1i, int32_t, GLint)
        QBX_GL_V1(TexCoord1iv, glTexCoord1iv, const GLint *)
        QBX_GL_S1(TexCoord1s, glTexCoord1s, int16_t, GLshort)
        QBX_GL_V1(TexCoord1sv, glTexCoord1sv, const GLshort *)

        QBX_GL_S2(TexCoord2d, glTexCoord2d, double, GLdouble, double, GLdouble)
        QBX_GL_V1(TexCoord2dv, glTexCoord2dv, const GLdouble *)
        QBX_GL_S2(TexCoord2f, glTexCoord2f, float, GLfloat, float, GLfloat)
        QBX_GL_V1(TexCoord2fv, glTexCoord2fv, const GLfloat *)
        QBX_GL_S2(TexCoord2i, glTexCoord2i, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(TexCoord2iv, glTexCoord2iv, const GLint *)
        QBX_GL_S2(TexCoord2s, glTexCoord2s, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(TexCoord2sv, glTexCoord2sv, const GLshort *)

        QBX_GL_S3(TexCoord3d, glTexCoord3d, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(TexCoord3dv, glTexCoord3dv, const GLdouble *)
        QBX_GL_S3(TexCoord3f, glTexCoord3f, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(TexCoord3fv, glTexCoord3fv, const GLfloat *)
        QBX_GL_S3(TexCoord3i, glTexCoord3i, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(TexCoord3iv, glTexCoord3iv, const GLint *)
        QBX_GL_S3(TexCoord3s, glTexCoord3s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(TexCoord3sv, glTexCoord3sv, const GLshort *)

        QBX_GL_S4(TexCoord4d, glTexCoord4d, double, GLdouble, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(TexCoord4dv, glTexCoord4dv, const GLdouble *)
        QBX_GL_S4(TexCoord4f, glTexCoord4f, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(TexCoord4fv, glTexCoord4fv, const GLfloat *)
        QBX_GL_S4(TexCoord4i, glTexCoord4i, int32_t, GLint, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(TexCoord4iv, glTexCoord4iv, const GLint *)
        QBX_GL_S4(TexCoord4s, glTexCoord4s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(TexCoord4sv, glTexCoord4sv, const GLshort *)

        QBX_GL_S2(Vertex2d, glVertex2d, double, GLdouble, double, GLdouble)
        QBX_GL_V1(Vertex2dv, glVertex2dv, const GLdouble *)
        QBX_GL_S2(Vertex2f, glVertex2f, float, GLfloat, float, GLfloat)
        QBX_GL_V1(Vertex2fv, glVertex2fv, const GLfloat *)
        QBX_GL_S2(Vertex2i, glVertex2i, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(Vertex2iv, glVertex2iv, const GLint *)
        QBX_GL_S2(Vertex2s, glVertex2s, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(Vertex2sv, glVertex2sv, const GLshort *)

        QBX_GL_S3(Vertex3d, glVertex3d, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(Vertex3dv, glVertex3dv, const GLdouble *)
        QBX_GL_S3(Vertex3f, glVertex3f, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(Vertex3fv, glVertex3fv, const GLfloat *)
        QBX_GL_S3(Vertex3i, glVertex3i, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(Vertex3iv, glVertex3iv, const GLint *)
        QBX_GL_S3(Vertex3s, glVertex3s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(Vertex3sv, glVertex3sv, const GLshort *)

        QBX_GL_S4(Vertex4d, glVertex4d, double, GLdouble, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(Vertex4dv, glVertex4dv, const GLdouble *)
        QBX_GL_S4(Vertex4f, glVertex4f, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(Vertex4fv, glVertex4fv, const GLfloat *)
        QBX_GL_S4(Vertex4i, glVertex4i, int32_t, GLint, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(Vertex4iv, glVertex4iv, const GLint *)
        QBX_GL_S4(Vertex4s, glVertex4s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(Vertex4sv, glVertex4sv, const GLshort *)

        QBX_GL_S2(RasterPos2d, glRasterPos2d, double, GLdouble, double, GLdouble)
        QBX_GL_V1(RasterPos2dv, glRasterPos2dv, const GLdouble *)
        QBX_GL_S2(RasterPos2f, glRasterPos2f, float, GLfloat, float, GLfloat)
        QBX_GL_V1(RasterPos2fv, glRasterPos2fv, const GLfloat *)
        QBX_GL_S2(RasterPos2i, glRasterPos2i, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(RasterPos2iv, glRasterPos2iv, const GLint *)
        QBX_GL_S2(RasterPos2s, glRasterPos2s, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(RasterPos2sv, glRasterPos2sv, const GLshort *)

        QBX_GL_S3(RasterPos3d, glRasterPos3d, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(RasterPos3dv, glRasterPos3dv, const GLdouble *)
        QBX_GL_S3(RasterPos3f, glRasterPos3f, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(RasterPos3fv, glRasterPos3fv, const GLfloat *)
        QBX_GL_S3(RasterPos3i, glRasterPos3i, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(RasterPos3iv, glRasterPos3iv, const GLint *)
        QBX_GL_S3(RasterPos3s, glRasterPos3s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(RasterPos3sv, glRasterPos3sv, const GLshort *)

        QBX_GL_S4(RasterPos4d, glRasterPos4d, double, GLdouble, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_V1(RasterPos4dv, glRasterPos4dv, const GLdouble *)
        QBX_GL_S4(RasterPos4f, glRasterPos4f, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_V1(RasterPos4fv, glRasterPos4fv, const GLfloat *)
        QBX_GL_S4(RasterPos4i, glRasterPos4i, int32_t, GLint, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_V1(RasterPos4iv, glRasterPos4iv, const GLint *)
        QBX_GL_S4(RasterPos4s, glRasterPos4s, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)
        QBX_GL_V1(RasterPos4sv, glRasterPos4sv, const GLshort *)

        QBX_GL_S4(Rectd, glRectd, double, GLdouble, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_S4(Rectf, glRectf, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_S4(Recti, glRecti, int32_t, GLint, int32_t, GLint, int32_t, GLint, int32_t, GLint)
        QBX_GL_S4(Rects, glRects, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort, int16_t, GLshort)

        void Rectdv(uintptr_t v1, uintptr_t v2) {
            if (CheckInSubGl() && glRectdv && v1 != 0 && v2 != 0) {
                glRectdv(reinterpret_cast<const GLdouble *>(v1), reinterpret_cast<const GLdouble *>(v2));
            }
        }

        void Rectfv(uintptr_t v1, uintptr_t v2) {
            if (CheckInSubGl() && glRectfv && v1 != 0 && v2 != 0) {
                glRectfv(reinterpret_cast<const GLfloat *>(v1), reinterpret_cast<const GLfloat *>(v2));
            }
        }

        void Rectiv(uintptr_t v1, uintptr_t v2) {
            if (CheckInSubGl() && glRectiv && v1 != 0 && v2 != 0) {
                glRectiv(reinterpret_cast<const GLint *>(v1), reinterpret_cast<const GLint *>(v2));
            }
        }

        void Rectsv(uintptr_t v1, uintptr_t v2) {
            if (CheckInSubGl() && glRectsv && v1 != 0 && v2 != 0) {
                glRectsv(reinterpret_cast<const GLshort *>(v1), reinterpret_cast<const GLshort *>(v2));
            }
        }

        QBX_GL_S1(Indexd, glIndexd, double, GLdouble)
        QBX_GL_V1(Indexdv, glIndexdv, const GLdouble *)
        QBX_GL_S1(Indexf, glIndexf, float, GLfloat)
        QBX_GL_V1(Indexfv, glIndexfv, const GLfloat *)
        QBX_GL_S1(Indexi, glIndexi, int32_t, GLint)
        QBX_GL_V1(Indexiv, glIndexiv, const GLint *)
        QBX_GL_S1(Indexs, glIndexs, int16_t, GLshort)
        QBX_GL_V1(Indexsv, glIndexsv, const GLshort *)
        QBX_GL_S1(Indexub, glIndexub, uint8_t, GLubyte)
        QBX_GL_V1(Indexubv, glIndexubv, const GLubyte *)

        void EdgeFlag(uint8_t flag) {
            CallGl(glEdgeFlag, ToGlBool(flag));
        }
        QBX_GL_V1(EdgeFlagv, glEdgeFlagv, const GLboolean *)

        // ── Primitives, vertex arrays & client state ──────────────────────────────

        void Begin(uint32_t mode) {
            CallGl(glBegin, static_cast<GLenum>(mode));
        }

        void End() {
            CallGl(glEnd);
        }
        QBX_GL_S1(ArrayElement, glArrayElement, int32_t, GLint)
        QBX_GL_S1(EnableClientState, glEnableClientState, uint32_t, GLenum)
        QBX_GL_S1(DisableClientState, glDisableClientState, uint32_t, GLenum)

        void VertexPointer(int32_t size, uint32_t type, int32_t stride, uintptr_t pointer) {
            CallGl(glVertexPointer, static_cast<GLint>(size), static_cast<GLenum>(type), static_cast<GLsizei>(stride), reinterpret_cast<const void *>(pointer));
        }

        void ColorPointer(int32_t size, uint32_t type, int32_t stride, uintptr_t pointer) {
            CallGl(glColorPointer, static_cast<GLint>(size), static_cast<GLenum>(type), static_cast<GLsizei>(stride), reinterpret_cast<const void *>(pointer));
        }

        void NormalPointer(uint32_t type, int32_t stride, uintptr_t pointer) {
            CallGl(glNormalPointer, static_cast<GLenum>(type), static_cast<GLsizei>(stride), reinterpret_cast<const void *>(pointer));
        }

        void TexCoordPointer(int32_t size, uint32_t type, int32_t stride, uintptr_t pointer) {
            CallGl(glTexCoordPointer, static_cast<GLint>(size), static_cast<GLenum>(type), static_cast<GLsizei>(stride),
                   reinterpret_cast<const void *>(pointer));
        }

        void IndexPointer(uint32_t type, int32_t stride, uintptr_t pointer) {
            CallGl(glIndexPointer, static_cast<GLenum>(type), static_cast<GLsizei>(stride), reinterpret_cast<const void *>(pointer));
        }

        void EdgeFlagPointer(int32_t stride, uintptr_t pointer) {
            CallGl(glEdgeFlagPointer, static_cast<GLsizei>(stride), reinterpret_cast<const void *>(pointer));
        }

        void InterleavedArrays(uint32_t format, int32_t stride, uintptr_t pointer) {
            if (CheckInSubGl() && glInterleavedArrays && pointer != 0) {
                glInterleavedArrays(static_cast<GLenum>(format), static_cast<GLsizei>(stride), reinterpret_cast<const void *>(pointer));
            }
        }

        void DrawArrays(uint32_t mode, int32_t first, int32_t count) {
            CallGl(glDrawArrays, static_cast<GLenum>(mode), static_cast<GLint>(first), static_cast<GLsizei>(count));
        }

        void DrawElements(uint32_t mode, int32_t count, uint32_t type, uintptr_t indices) {
            if (CheckInSubGl() && glDrawElements && count > 0 && indices != 0) {
                glDrawElements(static_cast<GLenum>(mode), static_cast<GLsizei>(count), static_cast<GLenum>(type), reinterpret_cast<const void *>(indices));
            }
        }

        // ── Matrix, viewport, clipping & state stack ──────────────────────────────

        QBX_GL_S1(MatrixMode, glMatrixMode, uint32_t, GLenum)

        void LoadIdentity() {
            CallGl(glLoadIdentity);
        }

        void PushMatrix() {
            CallGl(glPushMatrix);
        }

        void PopMatrix() {
            CallGl(glPopMatrix);
        }
        QBX_GL_V1(LoadMatrixd, glLoadMatrixd, const GLdouble *)
        QBX_GL_V1(LoadMatrixf, glLoadMatrixf, const GLfloat *)
        QBX_GL_V1(MultMatrixd, glMultMatrixd, const GLdouble *)
        QBX_GL_V1(MultMatrixf, glMultMatrixf, const GLfloat *)
        QBX_GL_S4(Rotated, glRotated, double, GLdouble, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_S4(Rotatef, glRotatef, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_S3(Scaled, glScaled, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_S3(Scalef, glScalef, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_S3(Translated, glTranslated, double, GLdouble, double, GLdouble, double, GLdouble)
        QBX_GL_S3(Translatef, glTranslatef, float, GLfloat, float, GLfloat, float, GLfloat)

        void Ortho(double left, double right, double bottom, double top, double znear, double zfar) {
            CallGl(glOrtho, left, right, bottom, top, znear, zfar);
        }

        void Frustum(double left, double right, double bottom, double top, double znear, double zfar) {
            CallGl(glFrustum, left, right, bottom, top, znear, zfar);
        }

        void Viewport(int32_t x, int32_t y, int32_t width, int32_t height) {
            CallGl(glViewport, x, y, width, height);
        }
        QBX_GL_S2(DepthRange, glDepthRange, double, GLclampd, double, GLclampd)
        QBX_GL_S4(Scissor, glScissor, int32_t, GLint, int32_t, GLint, int32_t, GLsizei, int32_t, GLsizei)
        QBX_GL_V2(ClipPlane, glClipPlane, uint32_t, GLenum, const GLdouble *)
        QBX_GL_V2(GetClipPlane, glGetClipPlane, uint32_t, GLenum, GLdouble *)
        QBX_GL_S1(PushAttrib, glPushAttrib, uint32_t, GLbitfield)

        void PopAttrib() {
            CallGl(glPopAttrib);
        }
        QBX_GL_S1(PushClientAttrib, glPushClientAttrib, uint32_t, GLbitfield)

        void PopClientAttrib() {
            CallGl(glPopClientAttrib);
        }

        void Perspective(double fovy, double aspect, double zNear, double zFar) {
            GluPerspective(fovy, aspect, zNear, zFar);
        }

        // ── Rasterization, blending, depth, stencil & framebuffer ops ─────────────

        QBX_GL_S1(Enable, glEnable, uint32_t, GLenum)
        QBX_GL_S1(Disable, glDisable, uint32_t, GLenum)
        QBX_GL_S1(Clear, glClear, uint32_t, GLbitfield)
        QBX_GL_S4(ClearColor, glClearColor, float, GLclampf, float, GLclampf, float, GLclampf, float, GLclampf)
        QBX_GL_S4(ClearAccum, glClearAccum, float, GLfloat, float, GLfloat, float, GLfloat, float, GLfloat)
        QBX_GL_S2(Accum, glAccum, uint32_t, GLenum, float, GLfloat)
        QBX_GL_S1(ClearDepth, glClearDepth, double, GLclampd)
        QBX_GL_S1(ClearIndex, glClearIndex, float, GLfloat)
        QBX_GL_S1(ClearStencil, glClearStencil, int32_t, GLint)

        void ColorMask(uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha) {
            CallGl(glColorMask, ToGlBool(red), ToGlBool(green), ToGlBool(blue), ToGlBool(alpha));
        }

        void DepthMask(uint8_t flag) {
            CallGl(glDepthMask, ToGlBool(flag));
        }
        QBX_GL_S1(IndexMask, glIndexMask, uint32_t, GLuint)
        QBX_GL_S1(DepthFunc, glDepthFunc, uint32_t, GLenum)
        QBX_GL_S2(AlphaFunc, glAlphaFunc, uint32_t, GLenum, float, GLclampf)
        QBX_GL_S2(BlendFunc, glBlendFunc, uint32_t, GLenum, uint32_t, GLenum)
        QBX_GL_S3(StencilFunc, glStencilFunc, uint32_t, GLenum, int32_t, GLint, uint32_t, GLuint)
        QBX_GL_S1(StencilMask, glStencilMask, uint32_t, GLuint)
        QBX_GL_S3(StencilOp, glStencilOp, uint32_t, GLenum, uint32_t, GLenum, uint32_t, GLenum)
        QBX_GL_S1(LogicOp, glLogicOp, uint32_t, GLenum)
        QBX_GL_S1(DrawBuffer, glDrawBuffer, uint32_t, GLenum)
        QBX_GL_S1(ReadBuffer, glReadBuffer, uint32_t, GLenum)
        QBX_GL_S1(CullFace, glCullFace, uint32_t, GLenum)
        QBX_GL_S1(FrontFace, glFrontFace, uint32_t, GLenum)
        QBX_GL_S2(PolygonMode, glPolygonMode, uint32_t, GLenum, uint32_t, GLenum)
        QBX_GL_S2(PolygonOffset, glPolygonOffset, float, GLfloat, float, GLfloat)
        QBX_GL_V1(PolygonStipple, glPolygonStipple, const GLubyte *)
        QBX_GL_V1(GetPolygonStipple, glGetPolygonStipple, GLubyte *)
        QBX_GL_S1(PointSize, glPointSize, float, GLfloat)
        QBX_GL_S1(LineWidth, glLineWidth, float, GLfloat)
        QBX_GL_S2(LineStipple, glLineStipple, int32_t, GLint, uint16_t, GLushort)
        QBX_GL_S2(Hint, glHint, uint32_t, GLenum, uint32_t, GLenum)

        void Finish() {
            CallGl(glFinish);
        }

        void Flush() {
            CallGl(glFlush);
        }

        // ── Lighting, materials & fog ─────────────────────────────────────────────

        QBX_GL_S1(ShadeModel, glShadeModel, uint32_t, GLenum)
        QBX_GL_S2(ColorMaterial, glColorMaterial, uint32_t, GLenum, uint32_t, GLenum)
        QBX_GL_S3(Lightf, glLightf, uint32_t, GLenum, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V3(Lightfv, glLightfv, uint32_t, GLenum, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S3(Lighti, glLighti, uint32_t, GLenum, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V3(Lightiv, glLightiv, uint32_t, GLenum, uint32_t, GLenum, const GLint *)
        QBX_GL_S2(LightModelf, glLightModelf, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V2(LightModelfv, glLightModelfv, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S2(LightModeli, glLightModeli, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V2(LightModeliv, glLightModeliv, uint32_t, GLenum, const GLint *)
        QBX_GL_S3(Materialf, glMaterialf, uint32_t, GLenum, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V3(Materialfv, glMaterialfv, uint32_t, GLenum, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S3(Materiali, glMateriali, uint32_t, GLenum, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V3(Materialiv, glMaterialiv, uint32_t, GLenum, uint32_t, GLenum, const GLint *)
        QBX_GL_S2(Fogf, glFogf, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V2(Fogfv, glFogfv, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S2(Fogi, glFogi, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V2(Fogiv, glFogiv, uint32_t, GLenum, const GLint *)

        // ── Textures, TexEnv & TexGen ─────────────────────────────────────────────

        void GenTextures(int32_t n, uintptr_t textures) {
            if (CheckInSubGl() && glGenTextures && n > 0 && textures != 0) {
                glGenTextures(static_cast<GLsizei>(n), reinterpret_cast<GLuint *>(textures));
            }
        }

        void DeleteTextures(int32_t n, uintptr_t textures) {
            if (CheckInSubGl() && glDeleteTextures && n > 0 && textures != 0) {
                glDeleteTextures(static_cast<GLsizei>(n), reinterpret_cast<const GLuint *>(textures));
            }
        }
        QBX_GL_S2(BindTexture, glBindTexture, uint32_t, GLenum, uint32_t, GLuint)

        void PrioritizeTextures(int32_t n, uintptr_t textures, uintptr_t priorities) {
            if (CheckInSubGl() && glPrioritizeTextures && n > 0 && textures != 0 && priorities != 0) {
                glPrioritizeTextures(static_cast<GLsizei>(n), reinterpret_cast<const GLuint *>(textures), reinterpret_cast<const GLclampf *>(priorities));
            }
        }

        void TexImage1D(uint32_t target, int32_t level, int32_t internalformat, int32_t width, int32_t border, uint32_t format, uint32_t type,
                        uintptr_t pixels) {
            CallGl(glTexImage1D, static_cast<GLenum>(target), level, internalformat, static_cast<GLsizei>(width), border, static_cast<GLenum>(format),
                   static_cast<GLenum>(type), reinterpret_cast<const void *>(pixels));
        }

        void TexImage2D(uint32_t target, int32_t level, int32_t internalFormat, int32_t width, int32_t height, int32_t border, uint32_t format, uint32_t type,
                        uintptr_t pixels) {
            CallGl(glTexImage2D, static_cast<GLenum>(target), level, internalFormat, static_cast<GLsizei>(width), static_cast<GLsizei>(height), border,
                   static_cast<GLenum>(format), static_cast<GLenum>(type), reinterpret_cast<const void *>(pixels));
        }

        void TexSubImage1D(uint32_t target, int32_t level, int32_t xoffset, int32_t width, uint32_t format, uint32_t type, uintptr_t pixels) {
            if (CheckInSubGl() && glTexSubImage1D && pixels != 0) {
                glTexSubImage1D(static_cast<GLenum>(target), level, xoffset, static_cast<GLsizei>(width), static_cast<GLenum>(format),
                                static_cast<GLenum>(type), reinterpret_cast<const void *>(pixels));
            }
        }

        void TexSubImage2D(uint32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t width, int32_t height, uint32_t format, uint32_t type,
                           uintptr_t pixels) {
            if (CheckInSubGl() && glTexSubImage2D && pixels != 0) {
                glTexSubImage2D(static_cast<GLenum>(target), level, xoffset, yoffset, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
                                static_cast<GLenum>(format), static_cast<GLenum>(type), reinterpret_cast<const void *>(pixels));
            }
        }

        void CopyTexImage1D(uint32_t target, int32_t level, uint32_t internalformat, int32_t x, int32_t y, int32_t width, int32_t border) {
            CallGl(glCopyTexImage1D, static_cast<GLenum>(target), level, static_cast<GLenum>(internalformat), x, y, static_cast<GLsizei>(width), border);
        }

        void CopyTexImage2D(uint32_t target, int32_t level, uint32_t internalformat, int32_t x, int32_t y, int32_t width, int32_t height, int32_t border) {
            CallGl(glCopyTexImage2D, static_cast<GLenum>(target), level, static_cast<GLenum>(internalformat), x, y, static_cast<GLsizei>(width),
                   static_cast<GLsizei>(height), border);
        }

        void CopyTexSubImage1D(uint32_t target, int32_t level, int32_t xoffset, int32_t x, int32_t y, int32_t width) {
            CallGl(glCopyTexSubImage1D, static_cast<GLenum>(target), level, xoffset, x, y, static_cast<GLsizei>(width));
        }

        void CopyTexSubImage2D(uint32_t target, int32_t level, int32_t xoffset, int32_t yoffset, int32_t x, int32_t y, int32_t width, int32_t height) {
            CallGl(glCopyTexSubImage2D, static_cast<GLenum>(target), level, xoffset, yoffset, x, y, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
        }

        QBX_GL_S3(TexParameterf, glTexParameterf, uint32_t, GLenum, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V3(TexParameterfv, glTexParameterfv, uint32_t, GLenum, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S3(TexParameteri, glTexParameteri, uint32_t, GLenum, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V3(TexParameteriv, glTexParameteriv, uint32_t, GLenum, uint32_t, GLenum, const GLint *)
        QBX_GL_S3(TexEnvf, glTexEnvf, uint32_t, GLenum, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V3(TexEnvfv, glTexEnvfv, uint32_t, GLenum, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S3(TexEnvi, glTexEnvi, uint32_t, GLenum, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V3(TexEnviv, glTexEnviv, uint32_t, GLenum, uint32_t, GLenum, const GLint *)
        QBX_GL_S3(TexGend, glTexGend, uint32_t, GLenum, uint32_t, GLenum, double, GLdouble)
        QBX_GL_V3(TexGendv, glTexGendv, uint32_t, GLenum, uint32_t, GLenum, const GLdouble *)
        QBX_GL_S3(TexGenf, glTexGenf, uint32_t, GLenum, uint32_t, GLenum, float, GLfloat)
        QBX_GL_V3(TexGenfv, glTexGenfv, uint32_t, GLenum, uint32_t, GLenum, const GLfloat *)
        QBX_GL_S3(TexGeni, glTexGeni, uint32_t, GLenum, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_V3(TexGeniv, glTexGeniv, uint32_t, GLenum, uint32_t, GLenum, const GLint *)

        // ── Pixel operations & bitmaps ────────────────────────────────────────────

        void Bitmap(int32_t width, int32_t height, float xorig, float yorig, float xmove, float ymove, uintptr_t bitmap) {
            CallGl(glBitmap, static_cast<GLsizei>(width), static_cast<GLsizei>(height), xorig, yorig, xmove, ymove, reinterpret_cast<const GLubyte *>(bitmap));
        }

        void CopyPixels(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t type) {
            CallGl(glCopyPixels, x, y, static_cast<GLsizei>(width), static_cast<GLsizei>(height), static_cast<GLenum>(type));
        }

        void DrawPixels(int32_t width, int32_t height, uint32_t format, uint32_t type, uintptr_t pixels) {
            if (CheckInSubGl() && glDrawPixels && pixels != 0) {
                glDrawPixels(static_cast<GLsizei>(width), static_cast<GLsizei>(height), static_cast<GLenum>(format), static_cast<GLenum>(type),
                             reinterpret_cast<const void *>(pixels));
            }
        }

        void ReadPixels(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t format, uint32_t type, uintptr_t pixels) {
            if (CheckInSubGl() && glReadPixels && pixels != 0) {
                glReadPixels(x, y, static_cast<GLsizei>(width), static_cast<GLsizei>(height), static_cast<GLenum>(format), static_cast<GLenum>(type),
                             reinterpret_cast<void *>(pixels));
            }
        }
        QBX_GL_V3(PixelMapfv, glPixelMapfv, uint32_t, GLenum, int32_t, GLsizei, const GLfloat *)
        QBX_GL_V3(PixelMapuiv, glPixelMapuiv, uint32_t, GLenum, int32_t, GLsizei, const GLuint *)
        QBX_GL_V3(PixelMapusv, glPixelMapusv, uint32_t, GLenum, int32_t, GLsizei, const GLushort *)
        QBX_GL_S2(PixelStoref, glPixelStoref, uint32_t, GLenum, float, GLfloat)
        QBX_GL_S2(PixelStorei, glPixelStorei, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_S2(PixelTransferf, glPixelTransferf, uint32_t, GLenum, float, GLfloat)
        QBX_GL_S2(PixelTransferi, glPixelTransferi, uint32_t, GLenum, int32_t, GLint)
        QBX_GL_S2(PixelZoom, glPixelZoom, float, GLfloat, float, GLfloat)

        // ── Evaluators ────────────────────────────────────────────────────────────

        void Map1d(uint32_t target, double u1, double u2, int32_t stride, int32_t order, uintptr_t points) {
            CallGlPtr<const GLdouble *>(glMap1d, points, static_cast<GLenum>(target), u1, u2, stride, order);
        }

        void Map1f(uint32_t target, float u1, float u2, int32_t stride, int32_t order, uintptr_t points) {
            CallGlPtr<const GLfloat *>(glMap1f, points, static_cast<GLenum>(target), u1, u2, stride, order);
        }

        void Map2d(uint32_t target, double u1, double u2, int32_t ustride, int32_t uorder, double v1, double v2, int32_t vstride, int32_t vorder,
                   uintptr_t points) {
            CallGlPtr<const GLdouble *>(glMap2d, points, static_cast<GLenum>(target), u1, u2, ustride, uorder, v1, v2, vstride, vorder);
        }

        void Map2f(uint32_t target, float u1, float u2, int32_t ustride, int32_t uorder, float v1, float v2, int32_t vstride, int32_t vorder,
                   uintptr_t points) {
            CallGlPtr<const GLfloat *>(glMap2f, points, static_cast<GLenum>(target), u1, u2, ustride, uorder, v1, v2, vstride, vorder);
        }
        QBX_GL_S3(MapGrid1d, glMapGrid1d, int32_t, GLint, double, GLdouble, double, GLdouble)
        QBX_GL_S3(MapGrid1f, glMapGrid1f, int32_t, GLint, float, GLfloat, float, GLfloat)

        void MapGrid2d(int32_t un, double u1, double u2, int32_t vn, double v1, double v2) {
            CallGl(glMapGrid2d, un, u1, u2, vn, v1, v2);
        }

        void MapGrid2f(int32_t un, float u1, float u2, int32_t vn, float v1, float v2) {
            CallGl(glMapGrid2f, un, u1, u2, vn, v1, v2);
        }
        QBX_GL_S1(EvalCoord1d, glEvalCoord1d, double, GLdouble)
        QBX_GL_V1(EvalCoord1dv, glEvalCoord1dv, const GLdouble *)
        QBX_GL_S1(EvalCoord1f, glEvalCoord1f, float, GLfloat)
        QBX_GL_V1(EvalCoord1fv, glEvalCoord1fv, const GLfloat *)
        QBX_GL_S2(EvalCoord2d, glEvalCoord2d, double, GLdouble, double, GLdouble)
        QBX_GL_V1(EvalCoord2dv, glEvalCoord2dv, const GLdouble *)
        QBX_GL_S2(EvalCoord2f, glEvalCoord2f, float, GLfloat, float, GLfloat)
        QBX_GL_V1(EvalCoord2fv, glEvalCoord2fv, const GLfloat *)
        QBX_GL_S3(EvalMesh1, glEvalMesh1, uint32_t, GLenum, int32_t, GLint, int32_t, GLint)

        void EvalMesh2(uint32_t mode, int32_t i1, int32_t i2, int32_t j1, int32_t j2) {
            CallGl(glEvalMesh2, static_cast<GLenum>(mode), i1, i2, j1, j2);
        }
        QBX_GL_S1(EvalPoint1, glEvalPoint1, int32_t, GLint)
        QBX_GL_S2(EvalPoint2, glEvalPoint2, int32_t, GLint, int32_t, GLint)

        // ── Display lists, selection & feedback ───────────────────────────────────

        QBX_GL_S2(NewList, glNewList, uint32_t, GLuint, uint32_t, GLenum)

        void EndList() {
            CallGl(glEndList);
        }
        QBX_GL_S1(CallList, glCallList, uint32_t, GLuint)

        void CallLists(int32_t n, uint32_t type, uintptr_t lists) {
            if (CheckInSubGl() && glCallLists && n > 0 && lists != 0) {
                glCallLists(static_cast<GLsizei>(n), static_cast<GLenum>(type), reinterpret_cast<const void *>(lists));
            }
        }
        QBX_GL_S2(DeleteLists, glDeleteLists, uint32_t, GLuint, int32_t, GLsizei)
        QBX_GL_S1(ListBase, glListBase, uint32_t, GLuint)

        void InitNames() {
            CallGl(glInitNames);
        }
        QBX_GL_S1(PushName, glPushName, uint32_t, GLuint)

        void PopName() {
            CallGl(glPopName);
        }
        QBX_GL_S1(LoadName, glLoadName, uint32_t, GLuint)

        void SelectBuffer(int32_t size, uintptr_t buffer) {
            if (CheckInSubGl() && glSelectBuffer && size > 0 && buffer != 0) {
                glSelectBuffer(static_cast<GLsizei>(size), reinterpret_cast<GLuint *>(buffer));
            }
        }

        void FeedbackBuffer(int32_t size, uint32_t type, uintptr_t buffer) {
            if (CheckInSubGl() && glFeedbackBuffer && size > 0 && buffer != 0) {
                glFeedbackBuffer(static_cast<GLsizei>(size), static_cast<GLenum>(type), reinterpret_cast<GLfloat *>(buffer));
            }
        }
        QBX_GL_S1(PassThrough, glPassThrough, float, GLfloat)

        // ── Queries ───────────────────────────────────────────────────────────────

        uint8_t AreTexturesResident(int32_t n, uintptr_t textures, uintptr_t residences) {
            if (!CheckInSubGl() || !glAreTexturesResident || n <= 0 || textures == 0 || residences == 0) {
                return 0;
            }
            return static_cast<uint8_t>(
                glAreTexturesResident(static_cast<GLsizei>(n), reinterpret_cast<const GLuint *>(textures), reinterpret_cast<GLboolean *>(residences)));
        }

        uint32_t GenLists(int32_t range) {
            return CallGlRet<uint32_t>(glGenLists, 0u, static_cast<GLsizei>(range));
        }

        uint32_t GetError() {
            return CallGlRet<uint32_t>(glGetError, 0u);
        }

        DString GetString(uint32_t name) {
            if (!CheckInSubGl() || !glGetString) {
                return DString();
            }
            const GLubyte *str = glGetString(static_cast<GLenum>(name));
            return str ? DString(reinterpret_cast<const char *>(str)) : DString();
        }

        uint8_t IsEnabled(uint32_t cap) {
            return CallGlRet<uint8_t>(glIsEnabled, 0, static_cast<GLenum>(cap));
        }

        uint8_t IsList(uint32_t list) {
            return CallGlRet<uint8_t>(glIsList, 0, static_cast<GLuint>(list));
        }

        uint8_t IsTexture(uint32_t texture) {
            return CallGlRet<uint8_t>(glIsTexture, 0, static_cast<GLuint>(texture));
        }

        int32_t RenderMode(uint32_t mode) {
            return CallGlRet<int32_t>(glRenderMode, 0, static_cast<GLenum>(mode));
        }

        QBX_GL_V2(GetBooleanv, glGetBooleanv, uint32_t, GLenum, GLboolean *)
        QBX_GL_V2(GetDoublev, glGetDoublev, uint32_t, GLenum, GLdouble *)
        QBX_GL_V2(GetFloatv, glGetFloatv, uint32_t, GLenum, GLfloat *)
        QBX_GL_V2(GetIntegerv, glGetIntegerv, uint32_t, GLenum, GLint *)
        QBX_GL_V3(GetLightfv, glGetLightfv, uint32_t, GLenum, uint32_t, GLenum, GLfloat *)
        QBX_GL_V3(GetLightiv, glGetLightiv, uint32_t, GLenum, uint32_t, GLenum, GLint *)
        QBX_GL_V3(GetMapdv, glGetMapdv, uint32_t, GLenum, uint32_t, GLenum, GLdouble *)
        QBX_GL_V3(GetMapfv, glGetMapfv, uint32_t, GLenum, uint32_t, GLenum, GLfloat *)
        QBX_GL_V3(GetMapiv, glGetMapiv, uint32_t, GLenum, uint32_t, GLenum, GLint *)
        QBX_GL_V3(GetMaterialfv, glGetMaterialfv, uint32_t, GLenum, uint32_t, GLenum, GLfloat *)
        QBX_GL_V3(GetMaterialiv, glGetMaterialiv, uint32_t, GLenum, uint32_t, GLenum, GLint *)
        QBX_GL_V2(GetPixelMapfv, glGetPixelMapfv, uint32_t, GLenum, GLfloat *)
        QBX_GL_V2(GetPixelMapuiv, glGetPixelMapuiv, uint32_t, GLenum, GLuint *)
        QBX_GL_V2(GetPixelMapusv, glGetPixelMapusv, uint32_t, GLenum, GLushort *)
        QBX_GL_V2(GetPointerv, glGetPointerv, uint32_t, GLenum, void **)
        QBX_GL_V3(GetTexEnvfv, glGetTexEnvfv, uint32_t, GLenum, uint32_t, GLenum, GLfloat *)
        QBX_GL_V3(GetTexEnviv, glGetTexEnviv, uint32_t, GLenum, uint32_t, GLenum, GLint *)
        QBX_GL_V3(GetTexGendv, glGetTexGendv, uint32_t, GLenum, uint32_t, GLenum, GLdouble *)
        QBX_GL_V3(GetTexGenfv, glGetTexGenfv, uint32_t, GLenum, uint32_t, GLenum, GLfloat *)
        QBX_GL_V3(GetTexGeniv, glGetTexGeniv, uint32_t, GLenum, uint32_t, GLenum, GLint *)
        QBX_GL_V3(GetTexParameterfv, glGetTexParameterfv, uint32_t, GLenum, uint32_t, GLenum, GLfloat *)
        QBX_GL_V3(GetTexParameteriv, glGetTexParameteriv, uint32_t, GLenum, uint32_t, GLenum, GLint *)
        QBX_GL_V4(GetTexLevelParameterfv, glGetTexLevelParameterfv, uint32_t, GLenum, int32_t, GLint, uint32_t, GLenum, GLfloat *)
        QBX_GL_V4(GetTexLevelParameteriv, glGetTexLevelParameteriv, uint32_t, GLenum, int32_t, GLint, uint32_t, GLenum, GLint *)

        void GetTexImage(uint32_t target, int32_t level, uint32_t format, uint32_t type, uintptr_t pixels) {
            CallGlPtr<void *>(glGetTexImage, pixels, static_cast<GLenum>(target), level, static_cast<GLenum>(format), static_cast<GLenum>(type));
        }

#undef QBX_GL_S1
#undef QBX_GL_S2
#undef QBX_GL_S3
#undef QBX_GL_S4
#undef QBX_GL_V1
#undef QBX_GL_V2
#undef QBX_GL_V3
#undef QBX_GL_V4

    } // namespace Gl
} // namespace QBX
