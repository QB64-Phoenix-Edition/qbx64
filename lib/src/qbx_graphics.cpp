#include "qbx_graphics.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

namespace QBC {

    // Static class-member definitions.
    std::atomic<bool> Graphics::m_active(false);
    int64_t Graphics::m_destHandle = -10;
    bool Graphics::m_destHandleSet = false;
    int64_t Graphics::m_sourceHandle = -10;
    bool Graphics::m_sourceHandleSet = false;
    float Graphics::m_cursorX = 0.0f;
    float Graphics::m_cursorY = 0.0f;
    int64_t Graphics::m_textCols = 80;
    int64_t Graphics::m_textRows = 25;
    int64_t Graphics::m_fontWidth = 8;
    int64_t Graphics::m_fontHeight = 16;
    int64_t Graphics::m_cursorCol = 1;
    int64_t Graphics::m_cursorRow = 1;
    bool Graphics::m_cursorVisible = false;
    uint8_t Graphics::m_textFg = 7;
    uint8_t Graphics::m_textBg = 0;
    std::vector<Graphics::TextCell> Graphics::m_textBuffer;
    bool Graphics::m_textDirty = true;
    bool Graphics::m_resizable = true;
    bool Graphics::m_initiallyHidden = false;
    std::atomic<bool> Graphics::m_suppressAutoCreate(false);
    std::string Graphics::m_title;
    int64_t Graphics::m_icon = 0;
    std::mutex Graphics::m_textMutex;

    namespace GraphicsInternal {

        std::vector<Image> g_images;
        std::vector<int64_t> g_imageModes;
        std::vector<Texture2D> g_textures;
        std::vector<std::size_t> g_freeImageIndices;

        Texture2D &GetTexture(int64_t handle) {
            if (g_textures.size() < g_images.size()) {
                g_textures.resize(g_images.size());
            }
            if (handle < 0 || handle >= static_cast<int64_t>(g_textures.size())) {
                handle = 0;
            }
            Texture2D &tex = g_textures[static_cast<std::size_t>(handle)];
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
            InitWindow(640, 480, m_title.empty() ? "QBX64" : m_title.c_str());
            SetTargetFPS(60);

            // Ensure a default screen image and its GPU texture exist.
            GraphicsInternal::GetImage(0);
            GraphicsInternal::GetTexture(0);

            GraphicsInternal::LoadBuiltinFonts();

            m_suppressAutoCreate.store(false);
            m_active.store(true);
            if (!m_destHandleSet) {
                m_destHandle = 0;
            }
            if (!m_sourceHandleSet) {
                m_sourceHandle = 0;
            }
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

    void Graphics::SetInitiallyHidden(bool hidden) {
        m_initiallyHidden = hidden;
    }

    void Graphics::SetSuppressAutoCreate(bool suppress) {
        m_suppressAutoCreate.store(suppress);
    }

    void Graphics::EnsureInit() {
        if (m_active.load() || m_suppressAutoCreate.load()) {
            return;
        }
        Init();
    }

} // namespace QBC
