// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_graphics.hpp"
#include "console/qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"
#include "system/qbx_mainloop.hpp"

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
        if (gc.IsActive() || gc.IsSuppressAutoCreate() || Console::IsConsoleOnly()) {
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

    uint32_t Graphics::PaletteColor(int32_t attribute, int64_t handle) {
        const GraphicsContext &gc = GraphicsContext::Instance();
        return gc.PaletteColor(attribute, handle);
    }

    void Graphics::PaletteColor(int32_t attribute, uint32_t newColor, int64_t handle) {
        GraphicsContext::Instance().PaletteColor(attribute, newColor, handle);
    }

    void Graphics::ResetPalette(int64_t handle) {
        GraphicsContext::Instance().ResetPalette(handle);
    }

    void Graphics::PaletteUsingRaw(const void *data, size_t elementSize, bool isSigned, int64_t availableCount, int64_t count, int64_t handle) {
        GraphicsContext::Instance().PaletteUsing(data, elementSize, isSigned, availableCount, count, handle);
    }

    int64_t Graphics::ClearColor(int64_t handle) {
        const GraphicsContext &gc = GraphicsContext::Instance();
        return gc.ClearColor(handle);
    }

    void Graphics::ClearColor(std::optional<uint32_t> color, int64_t handle) {
        GraphicsContext::Instance().ClearColor(color, handle);
    }

    void Graphics::SetAlpha(uint8_t alpha, std::optional<uint32_t> color1, std::optional<uint32_t> color2, int64_t handle) {
        GraphicsContext::Instance().SetAlpha(alpha, color1, color2, handle);
    }

    uint32_t Graphics::DefaultColor(int64_t handle) {
        return GraphicsContext::Instance().DefaultColor(handle);
    }

    void Graphics::CopyPalette(int64_t sourceHandle, int64_t destHandle) {
        GraphicsContext::Instance().CopyPalette(sourceHandle, destHandle);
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

    void Graphics::DepthBuffer(int32_t mode, int64_t handle) {
        GraphicsContext::Instance().DepthBuffer(mode, handle);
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

    void Graphics::DisplayOrder(int32_t a, int32_t b, int32_t c, int32_t d) {
        std::vector<int32_t> layers;
        if (a >= 0) {
            layers.push_back(a);
        }
        if (b >= 0) {
            layers.push_back(b);
        }
        if (c >= 0) {
            layers.push_back(c);
        }
        if (d >= 0) {
            layers.push_back(d);
        }
        GraphicsContext::Instance().SetDisplayOrder(layers);
    }

    int64_t Graphics::LoadFont(const DString &source, int64_t size, const char *style) {
        return GraphicsContext::Instance().LoadFont(source, size, style ? style : "");
    }

    void Graphics::FreeFont(int64_t handle) {
        GraphicsContext::Instance().FreeFont(handle);
    }

    int64_t Graphics::PrintWidth(const char *text, int64_t imageHandle) {
        return GraphicsContext::Instance().PrintWidth(text, imageHandle);
    }

    int64_t Graphics::UPrintWidth(const char *text, int32_t utfEncoding, int64_t fontHandle) {
        return GraphicsContext::Instance().UPrintWidth(text, utfEncoding, fontHandle);
    }

    int64_t Graphics::UCharPos(const char *text, void *outArray, int64_t outArraySize, int32_t encoding, int64_t fontHandle) {
        return GraphicsContext::Instance().UCharPos(text, outArray, outArraySize, encoding, fontHandle);
    }

    float Graphics::PMap(float coord, int32_t mode) {
        return GraphicsContext::Instance().PMap(GraphicsContext::Instance().GetDest(), coord, mode);
    }

    void Graphics::Window(bool screen, float x1, float y1, float x2, float y2) {
        GraphicsContext::Instance().Window(GraphicsContext::Instance().GetDest(), screen, x1, y1, x2, y2);
    }

    void Graphics::Window() {
        GraphicsContext::Instance().ResetWindow(GraphicsContext::Instance().GetDest());
    }

    void Graphics::View(bool screen, int32_t x1, int32_t y1, int32_t x2, int32_t y2, std::optional<uint32_t> fill, std::optional<uint32_t> border) {
        GraphicsContext::Instance().View(GraphicsContext::Instance().GetDest(), screen, x1, y1, x2, y2, fill, border);
    }

    void Graphics::View() {
        GraphicsContext::Instance().ResetView(GraphicsContext::Instance().GetDest());
    }

    void Graphics::ViewPrint(int64_t topLine, int64_t bottomLine) {
        GraphicsContext::Instance().ViewPrint(GraphicsContext::Instance().GetDest(), topLine, bottomLine);
    }

    void Graphics::ViewPrint() {
        GraphicsContext::Instance().ResetViewPrint(GraphicsContext::Instance().GetDest());
    }

    void Graphics::GlRender(int32_t mode) {
        switch (static_cast<GlRenderMode>(mode)) {
        case GlRenderMode::Behind:
            // OpenGL layer behind software.
            DisplayOrder(static_cast<int32_t>(DisplayLayer::GlRender), static_cast<int32_t>(DisplayLayer::Software),
                         static_cast<int32_t>(DisplayLayer::Hardware), static_cast<int32_t>(DisplayLayer::Hardware1));
            break;
        case GlRenderMode::OnTop:
            // Default: software, hardware, GL render, hardware1.
            DisplayOrder(static_cast<int32_t>(DisplayLayer::Software), static_cast<int32_t>(DisplayLayer::Hardware),
                         static_cast<int32_t>(DisplayLayer::GlRender), static_cast<int32_t>(DisplayLayer::Hardware1));
            break;
        case GlRenderMode::Only:
            // Only OpenGL rendering.
            DisplayOrder(static_cast<int32_t>(DisplayLayer::GlRender));
            break;
        }
    }

} // namespace QBX
