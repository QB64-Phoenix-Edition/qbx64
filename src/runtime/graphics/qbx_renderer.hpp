#pragma once

#include "../qbx_color.hpp"

#include <cstdint>

namespace QBX {
    namespace Renderer {

        // Initialise/shutdown the OpenGL rendering state.  The caller is responsible
        // for ensuring a GL context is current before Init() is called.
        void Init(int width, int height);
        void Shutdown();

        // Current render target size (window or last SetViewport).
        int FrameWidth();
        int FrameHeight();

        // Set the top-level viewport and ortho projection.
        void SetViewport(int width, int height);
        void SetViewportRect(int vpX, int vpY, int vpW, int vpH, int virtW, int virtH);

        // Clear the current render target.
        void Clear(uint32_t color);

        // Begin/end a frame.  EndFrame flushes the render batch; the caller should
        // swap buffers separately through QBX::Window::SwapBuffers().
        void BeginFrame();
        void EndFrame();
        void Restore2DState();

        // 2D drawing primitives.
        void DrawTexture(uint32_t textureId, int textureWidth, int textureHeight, const float srcRect[4], float x, float y, uint32_t tint = 0xFFFFFFFFu);
        void DrawTextureScaled(uint32_t textureId, int textureWidth, int textureHeight, const float srcRect[4], const float dstRect[4],
                               uint32_t tint = 0xFFFFFFFFu);
        void DrawRectangle(int x, int y, int w, int h, uint32_t color);
        void DrawTextCodepoint(const ::RendererFont &font, int codepoint, float x, float y, float size, uint32_t color);

        // Texture upload.
        uint32_t LoadTextureFromImage(const ::Image &img);
        uint32_t LoadTextureFromData(int width, int height, const void *data, int32_t format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        void UpdateTexture(uint32_t id, int x, int y, int width, int height, const void *data, int32_t format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        void SetTextureFilter(uint32_t id, bool smooth);
        void UnloadTexture(uint32_t id);

        // Render texture (FBO) helpers.
        struct RenderTexture {
            uint32_t id = 0;      // FBO id.
            uint32_t texture = 0; // Color texture id.
            int width = 0;
            int height = 0;
        };

        bool SupportsRenderTextures();
        RenderTexture LoadRenderTexture(int width, int height);
        void UnloadRenderTexture(const RenderTexture &rt);

        void BeginTextureMode(const RenderTexture &rt);
        void EndTextureMode();

    } // namespace Renderer
} // namespace QBX
