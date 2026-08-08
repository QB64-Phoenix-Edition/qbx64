#include "qbx_graphics.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

namespace QBC {

    // Static class-member definitions.
    std::atomic<bool> Graphics::m_active(false);
    int64_t Graphics::m_destHandle = 0;
    int64_t Graphics::m_sourceHandle = 0;
    float Graphics::m_cursorX = 0.0f;
    float Graphics::m_cursorY = 0.0f;
    bool Graphics::m_resizable = true;
    bool Graphics::m_initiallyHidden = false;
    std::atomic<bool> Graphics::m_suppressAutoCreate(false);

    namespace GraphicsInternal {

        // Reference aliases into the GraphicsContext singleton storage.  These are
        // kept so existing per-method graphics .cpp files that access the vectors
        // directly continue to compile while the real state lives in the
        // GraphicsContext singleton.
        std::vector<Image> &g_images = GraphicsContext::Instance().Images();
        std::vector<int64_t> &g_imageModes = GraphicsContext::Instance().ImageModes();
        std::vector<Texture2D> &g_textures = GraphicsContext::Instance().Textures();
        std::vector<std::size_t> &g_freeImageIndices = GraphicsContext::Instance().FreeImageIndices();
        std::vector<uint8_t> &g_imageConsole = GraphicsContext::Instance().ImageConsole();

    } // namespace GraphicsInternal

    int64_t Graphics::InitializeConsoleImage() {
        return GraphicsContext::Instance().InitializeConsoleImage();
    }

    int64_t Graphics::ConsoleImageHandle() {
        return GraphicsContext::Instance().ConsoleImageHandle();
    }

    bool Graphics::IsConsoleImage(int64_t handle) {
        return GraphicsContext::Instance().IsConsoleImage(handle);
    }

    void Graphics::Init() {
        GraphicsContext &gc = GraphicsContext::Instance();
        if (gc.IsActive()) {
            return;
        }

        if (Console::IsConsoleOnly()) {
            Error::Raise();
            return;
        }

        // Copy pre-Init configuration into the singleton.
        gc.SetInitiallyHidden(m_initiallyHidden);
        gc.SetResizable(m_resizable);
        gc.SetSuppressAutoCreate(m_suppressAutoCreate.load());

        gc.Init();

        m_active.store(true);
        m_destHandle = gc.GetDest();
        m_sourceHandle = gc.GetSource();
    }

    void Graphics::Cleanup() {
        GraphicsContext &gc = GraphicsContext::Instance();
        if (!gc.IsActive()) {
            return;
        }

        if (MainLoop::IsMainThread()) {
            gc.Cleanup();
        } else {
            MainLoop::RunOnMainThread([]() { GraphicsContext::Instance().Cleanup(); });
        }

        m_active.store(false);
        m_destHandle = 0;
        m_sourceHandle = 0;
    }

    bool Graphics::IsActive() {
        return GraphicsContext::Instance().IsActive();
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
        GraphicsContext::Instance().SetInitiallyHidden(hidden);
    }

    void Graphics::SetSuppressAutoCreate(bool suppress) {
        m_suppressAutoCreate.store(suppress);
        GraphicsContext::Instance().SetSuppressAutoCreate(suppress);
    }

    void Graphics::EnsureInit() {
        GraphicsContext &gc = GraphicsContext::Instance();
        if (gc.IsActive() || gc.IsSuppressAutoCreate()) {
            return;
        }
        Init();
    }

    void Graphics::Screen(int32_t mode, int32_t activePage, int32_t visualPage, int32_t passed) {
        GraphicsContext &gc = GraphicsContext::Instance();
        gc.Screen(mode, activePage, visualPage, passed);

        m_active.store(gc.IsActive());
        m_destHandle = gc.GetDest();
        m_sourceHandle = gc.GetSource();
    }

    void Graphics::PCopy(int64_t src, int64_t dst) {
        GraphicsContext::Instance().PCopy(src, dst);
    }

    void Graphics::Dest(int64_t handle) {
        GraphicsContext &gc = GraphicsContext::Instance();
        gc.Dest(handle);
        m_destHandle = gc.GetDest();
    }

    void Graphics::Source(int64_t handle) {
        GraphicsContext &gc = GraphicsContext::Instance();
        gc.Source(handle);
        m_sourceHandle = gc.GetSource();
    }

    int64_t Graphics::GetDest() {
        return m_destHandle;
    }

    int64_t Graphics::GetSource() {
        return m_sourceHandle;
    }

} // namespace QBC
