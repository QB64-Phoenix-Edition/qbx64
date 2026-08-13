#include "qbx_graphics.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"
#include "qbx_mainloop.hpp"

namespace QBX {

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

        gc.Init();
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
    }

    bool Graphics::IsActive() {
        return GraphicsContext::Instance().IsActive();
    }

    float Graphics::GetCursorX() {
        return GraphicsContext::Instance().GetDrawCursorX();
    }

    float Graphics::GetCursorY() {
        return GraphicsContext::Instance().GetDrawCursorY();
    }

    void Graphics::SetCursor(float x, float y) {
        GraphicsContext::Instance().SetDrawCursor(x, y);
    }

    void Graphics::SetInitiallyHidden(bool hidden) {
        GraphicsContext::Instance().SetInitiallyHidden(hidden);
    }

    void Graphics::SetSuppressAutoCreate(bool suppress) {
        GraphicsContext::Instance().SetSuppressAutoCreate(suppress);
    }

    void Graphics::EnsureInit() {
        GraphicsContext &gc = GraphicsContext::Instance();
        if (gc.IsActive() || gc.IsSuppressAutoCreate()) {
            return;
        }
        Init();
    }

    void Graphics::Screen(std::optional<int32_t> mode, std::optional<int32_t> activePage, std::optional<int32_t> visualPage) {
        GraphicsContext::Instance().Screen(mode, activePage, visualPage);
    }

    void Graphics::PCopy(int64_t src, int64_t dst) {
        GraphicsContext::Instance().PCopy(src, dst);
    }

    void Graphics::Dest(int64_t handle) {
        GraphicsContext::Instance().Dest(handle);
    }

    void Graphics::Source(int64_t handle) {
        GraphicsContext::Instance().Source(handle);
    }

    int64_t Graphics::GetDest() {
        return GraphicsContext::Instance().GetDest();
    }

    int64_t Graphics::GetSource() {
        return GraphicsContext::Instance().GetSource();
    }

    int64_t Graphics::GetDisplayHandle() {
        return GraphicsContext::Instance().GetDisplayHandle();
    }

    void Graphics::Blend(int64_t handle) {
        GraphicsContext::Instance().SetBlendEnabled(handle, true);
    }

    void Graphics::DontBlend(int64_t handle) {
        GraphicsContext::Instance().SetBlendEnabled(handle, false);
    }

    QBBool Graphics::BlendEnabled(int64_t handle) {
        return ToQBBool(GraphicsContext::Instance().GetBlendEnabled(handle));
    }

    void Graphics::Blink(bool enabled) {
        Console::SetBlink(enabled);
        GraphicsContext::Instance().SetBlinkEnabled(enabled);
    }

    QBBool Graphics::BlinkEnabled() {
        if (Console::IsConsoleOnly()) {
            return ToQBBool(Console::GetBlink());
        }
        if (GraphicsContext::Instance().IsActive()) {
            return ToQBBool(GraphicsContext::Instance().IsBlinkEnabled());
        }
        if (Console::IsActive()) {
            return ToQBBool(Console::GetBlink());
        }
        return QBTrue;
    }

    QBBool Graphics::AutoDisplay() {
        return ToQBBool(GraphicsContext::Instance().AutoDisplay());
    }

    void Graphics::SetAutoDisplay(bool enabled) {
        GraphicsContext::Instance().SetAutoDisplay(enabled);
    }

} // namespace QBX
