#pragma once

#include <cstdint>

namespace QBX {
    namespace Gl {

        using SubGlFn = void (*)();

        void RegisterSubGl(SubGlFn fn);
        [[nodiscard]] bool IsRegistered();
        void Render();
        [[nodiscard]] bool InSubGl();
        // Sets error 270 if not currently executing SUB _GL; returns true on success.
        [[nodiscard]] bool CheckInSubGl();

        void Accum(uint32_t op, float value);
        void AlphaFunc(uint32_t func, float ref);
        void Begin(uint32_t mode);
        void BindTexture(uint32_t target, uint32_t texture);
        void BlendFunc(uint32_t sfactor, uint32_t dfactor);
        void Clear(uint32_t mask);
        void ClearColor(float r, float g, float b, float a);
        void Color3f(float r, float g, float b);
        void Color4f(float r, float g, float b, float a);
        void Color4ub(uint8_t r, uint8_t g, uint8_t b, uint8_t a);
        void CullFace(uint32_t mode);
        void DeleteTextures(int32_t n, intptr_t textures);
        void DepthMask(uint8_t flag);
        void Disable(uint32_t cap);
        void Enable(uint32_t cap);
        void End();
        void Frustum(double left, double right, double bottom, double top, double znear, double zfar);
        void GenTextures(int32_t n, intptr_t textures);
        void LineWidth(float width);
        void LoadIdentity();
        void MatrixMode(uint32_t mode);
        void Normal3f(float x, float y, float z);
        void Ortho(double left, double right, double bottom, double top, double znear, double zfar);
        void PointSize(float size);
        void PolygonMode(uint32_t face, uint32_t mode);
        void PopMatrix();
        void PushMatrix();
        void Rotatef(float angle, float x, float y, float z);
        void Scalef(float x, float y, float z);
        void Scissor(int32_t x, int32_t y, int32_t width, int32_t height);
        void TexCoord2f(float s, float t);
        void TexImage2D(uint32_t target, int32_t level, int32_t internalFormat, int32_t width, int32_t height, int32_t border, uint32_t format, uint32_t type,
                        intptr_t pixels);
        void TexParameterf(uint32_t target, uint32_t pname, float param);
        void TexParameteri(uint32_t target, uint32_t pname, int32_t param);
        void Translatef(float x, float y, float z);
        void Vertex2f(float x, float y);
        void Vertex2i(int32_t x, int32_t y);
        void Vertex3f(float x, float y, float z);
        void Viewport(int32_t x, int32_t y, int32_t width, int32_t height);
        void Perspective(double fovy, double aspect, double zNear, double zFar);

    } // namespace Gl
} // namespace QBX
