#include "qbx_graphics.hpp"
#include "../raylib/include/raylib.h"
#include <vector>

namespace QBC {

    // Private storage for raylib resource handles.  These are intentionally
    // kept in this translation unit so that raylib types never appear in the
    // public header.
    namespace {
        std::vector<Image> g_images;
        std::vector<Texture2D> g_textures;
        RenderTexture2D g_screenTarget{};
    } // namespace

    // Static class-member definitions (basic types only, declared in the header).
    bool Graphics::m_active = false;
    int32_t Graphics::m_destHandle = 0;
    int32_t Graphics::m_sourceHandle = 0;

    void Graphics::Init() {
        if (m_active)
            return;
        SetConfigFlags(FLAG_WINDOW_RESIZABLE);
        InitWindow(640, 480, "QBX64");
        SetTargetFPS(60);
        g_screenTarget = LoadRenderTexture(640, 480);

        BeginTextureMode(g_screenTarget);
        ClearBackground(BLACK);
        EndTextureMode();

        m_active = true;
        m_destHandle = 0;
        m_sourceHandle = 0;
    }

    void Graphics::Cleanup() {
        if (!m_active)
            return;
        UnloadRenderTexture(g_screenTarget);
        CloseWindow();
        m_active = false;
    }

    bool Graphics::IsActive() {
        return m_active;
    }

    void Graphics::Screen(int32_t mode) {
        if (mode == 0) {
            Cleanup();
            return;
        }
        if (!m_active) {
            Init();
        }
    }

    int32_t Graphics::NewImage(int32_t w, int32_t h, int32_t bpp) {
        (void)w;
        (void)h;
        (void)bpp;
        TraceLog(LOG_INFO, "Runtime: func__newimage(%d, %d, %d)", w, h, bpp);
        return 1;
    }

    void Graphics::FreeImage(int32_t handle) {
        (void)handle;
    }

    void Graphics::Dest(int32_t handle) {
        m_destHandle = handle;
    }

    void Graphics::Source(int32_t handle) {
        m_sourceHandle = handle;
    }

    int32_t Graphics::GetDest() {
        return m_destHandle;
    }

    int32_t Graphics::GetSource() {
        return m_sourceHandle;
    }

    void Graphics::Cls(uint32_t color, int32_t method) {
        (void)method;
        if (!m_active)
            return;
        BeginTextureMode(g_screenTarget);
        ClearBackground(GetColor(color));
        EndTextureMode();
    }

    void Graphics::PSet(float x, float y, uint32_t color, int32_t flags) {
        (void)flags;
        if (!m_active)
            return;
        BeginTextureMode(g_screenTarget);
        DrawPixel(static_cast<int32_t>(x), static_cast<int32_t>(y), GetColor(color));
        EndTextureMode();
    }

    void Graphics::Line(float x1, float y1, float x2, float y2, uint32_t color, int32_t style, uint32_t pattern, int32_t flags) {
        (void)style;
        (void)pattern;
        if (!m_active)
            return;
        BeginTextureMode(g_screenTarget);
        if (flags & 1) {     // B
            if (flags & 2) { // BF
                DrawRectangle(static_cast<int32_t>(x1), static_cast<int32_t>(y1),
                              static_cast<int32_t>(x2 - x1), static_cast<int32_t>(y2 - y1), GetColor(color));
            } else {
                DrawRectangleLines(static_cast<int32_t>(x1), static_cast<int32_t>(y1),
                                   static_cast<int32_t>(x2 - x1), static_cast<int32_t>(y2 - y1), GetColor(color));
            }
        } else {
            DrawLine(static_cast<int32_t>(x1), static_cast<int32_t>(y1),
                     static_cast<int32_t>(x2), static_cast<int32_t>(y2), GetColor(color));
        }
        EndTextureMode();
    }

    void Graphics::Circle(double x, double y, double r, uint32_t color, double start, double end, double aspect, int32_t flags) {
        (void)start;
        (void)end;
        (void)aspect;
        if (!m_active)
            return;
        BeginTextureMode(g_screenTarget);
        if (flags & 4) {
            DrawCircle(static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<float>(r), GetColor(color));
        } else {
            DrawCircleLines(static_cast<int32_t>(x), static_cast<int32_t>(y), static_cast<float>(r), GetColor(color));
        }
        EndTextureMode();
    }

    void Graphics::PrintText(const char *text, int32_t x, int32_t y, uint32_t color) {
        if (!m_active || !text)
            return;
        BeginTextureMode(g_screenTarget);
        DrawText(text, x, y, 16, GetColor(color));
        EndTextureMode();
    }

    void Graphics::Present() {
        if (!m_active)
            return;
        BeginDrawing();
        ClearBackground(BLACK);
        // Raylib texture coordinates are flipped on Y.
        DrawTextureRec(g_screenTarget.texture,
                       {0, 0, static_cast<float>(g_screenTarget.texture.width),
                        static_cast<float>(-g_screenTarget.texture.height)},
                       {0, 0}, WHITE);
        EndDrawing();
    }

    uint32_t Graphics::RGB32(int32_t r, int32_t g, int32_t b, int32_t a) {
        Color c = {static_cast<unsigned char>(r), static_cast<unsigned char>(g),
                   static_cast<unsigned char>(b), static_cast<unsigned char>(a)};
        return static_cast<uint32_t>(ColorToInt(c));
    }

    int32_t Graphics::GetWidth(int32_t handle) {
        (void)handle;
        return 640;
    }

    int32_t Graphics::GetHeight(int32_t handle) {
        (void)handle;
        return 480;
    }

    int32_t Graphics::GetPixelSize(int32_t handle) {
        (void)handle;
        return 4;
    }

} // namespace QBC
