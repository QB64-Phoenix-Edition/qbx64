#include "qbx_graphics.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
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
    int32_t Graphics::m_textCols = 80;
    int32_t Graphics::m_textRows = 25;
    int32_t Graphics::m_fontWidth = 8;
    int32_t Graphics::m_fontHeight = 16;
    int32_t Graphics::m_cursorCol = 1;
    int32_t Graphics::m_cursorRow = 1;
    bool Graphics::m_cursorVisible = false;
    uint8_t Graphics::m_textFg = 7;
    uint8_t Graphics::m_textBg = 0;
    std::vector<Graphics::TextCell> Graphics::m_textBuffer;
    bool Graphics::m_textDirty = true;
    bool Graphics::m_resizable = true;
    bool Graphics::m_initiallyHidden = false;
    std::mutex Graphics::m_textMutex;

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

        if (Console::IsConsoleOnly()) {
            Error::Raise();
            return;
        }

        if (MainLoop::IsMainThread()) {
            unsigned int flags = FLAG_WINDOW_RESIZABLE;
            if (m_initiallyHidden) {
                flags |= FLAG_WINDOW_HIDDEN;
            }
            SetConfigFlags(flags);
            InitWindow(640, 480, "QBX64");
            SetTargetFPS(60);

            // Ensure a default screen image and its GPU texture exist.
            GraphicsInternal::GetImage(0);
            GraphicsInternal::GetTexture(0);

            GraphicsInternal::LoadBuiltinFonts();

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
            GraphicsInternal::UnloadBuiltinFonts();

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
