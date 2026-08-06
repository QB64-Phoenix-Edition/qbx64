#include "qbx_graphics.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    // Static class-member definitions.
    std::atomic<bool> Graphics::m_active(false);
    int32_t Graphics::m_destHandle = -10;
    int32_t Graphics::m_sourceHandle = -10;
    float Graphics::m_cursorX = 0.0f;
    float Graphics::m_cursorY = 0.0f;

    namespace GraphicsInternal {

        std::vector<Image> g_images;
        std::vector<int32_t> g_imageModes;
        std::vector<Texture2D> g_textures;

        Texture2D &GetTexture(int32_t handle) {
            if (g_textures.size() < g_images.size()) {
                g_textures.resize(g_images.size());
            }
            if (handle < 0 || handle >= static_cast<int32_t>(g_textures.size())) {
                handle = 0;
            }
            Texture2D &tex = g_textures[handle];
            if (tex.id == 0 && GetImage(handle).data != nullptr) {
                tex = LoadTextureFromImage(GetImage(handle));
            }
            return tex;
        }

    } // namespace GraphicsInternal

    void Graphics::Init() {
        if (m_active.load())
            return;

        if (MainLoop::IsMainThread()) {
            SetConfigFlags(FLAG_WINDOW_RESIZABLE);
            InitWindow(640, 480, "QBX64");
            SetTargetFPS(60);

            // Ensure a default screen image and its GPU texture exist.
            GraphicsInternal::GetImage(0);
            GraphicsInternal::GetTexture(0);

            m_active.store(true);
            m_destHandle = 0;
            m_sourceHandle = 0;
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::Init(); });
        }
    }

    void Graphics::Cleanup() {
        if (!m_active.load())
            return;

        if (MainLoop::IsMainThread()) {
            for (Texture2D &tex : GraphicsInternal::g_textures) {
                if (tex.id != 0) {
                    UnloadTexture(tex);
                }
            }
            GraphicsInternal::g_textures.clear();
            for (Image &img : GraphicsInternal::g_images) {
                if (img.data != nullptr) {
                    UnloadImage(img);
                }
            }
            GraphicsInternal::g_images.clear();
            GraphicsInternal::g_imageModes.clear();
            CloseWindow();
            m_active.store(false);
        } else {
            MainLoop::RunOnMainThread([]() { Graphics::Cleanup(); });
        }
    }

    bool Graphics::IsActive() {
        return m_active.load();
    }

    float Graphics::GetCursorX() {
        return m_cursorX;
    }

    float Graphics::GetCursorY() {
        return m_cursorY;
    }

    void Graphics::SetCursor(float x, float y) {
        m_cursorX = x;
        m_cursorY = y;
    }

} // namespace QBC
