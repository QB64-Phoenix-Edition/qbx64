// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "graphics/stb/stb_image.h"
#include "qbx_color.hpp"
#include "diagnostics/qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_graphics_internal.hpp"
#include "input/qbx_input_state.hpp"
#include "system/qbx_mainloop.hpp"
#include "string/qbx_string_util.hpp"
#include "window/qbx_window.hpp"

#include <cstdint>
#include <cstring>
#include <vector>

namespace QBX {
    Image LoadCurIcoImage(const uint8_t *data, int32_t dataSize);
}

namespace QBX {

    namespace {
        using Window::StandardCursor;

        constexpr struct {
            std::string_view name;
            StandardCursor style;
        } kStandardCursors[] = {
            {"DEFAULT", StandardCursor::Arrow},
            {"ARROW", StandardCursor::Arrow},
            {"LINK", StandardCursor::PointingHand},
            {"POINTINGHAND", StandardCursor::PointingHand},
            {"TEXT", StandardCursor::Text},
            {"IBEAM", StandardCursor::Text},
            {"CROSSHAIR", StandardCursor::Crosshair},
            {"VERTICAL", StandardCursor::ResizeVertical},
            {"RESIZENS", StandardCursor::ResizeVertical},
            {"HORIZONTAL", StandardCursor::ResizeHorizontal},
            {"RESIZEEW", StandardCursor::ResizeHorizontal},
            {"TOPLEFT_BOTTOMRIGHT", StandardCursor::ResizeNWSE},
            {"RESIZENWSE", StandardCursor::ResizeNWSE},
            {"TOPRIGHT_BOTTOMLEFT", StandardCursor::ResizeNESW},
            {"RESIZENESW", StandardCursor::ResizeNESW},
            {"MOVE", StandardCursor::Move},
            {"RESIZEALL", StandardCursor::Move},
            {"WAIT", StandardCursor::Wait},
            {"HELP", StandardCursor::Help},
            {"CYCLE", StandardCursor::Cycle},
            {"NOTALLOWED", StandardCursor::NotAllowed},
        };
    } // namespace

    QBBool Graphics::ScreenExists() {
        EnsureInit();
        return ToQBBool(Graphics::IsActive());
    }

    int64_t Graphics::ScreenX() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return static_cast<int64_t>(MainLoop::RunOnMainThread([]() { return Window::Position().x; }));
    }

    int64_t Graphics::ScreenY() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return static_cast<int64_t>(MainLoop::RunOnMainThread([]() { return Window::Position().y; }));
    }

    intptr_t Graphics::WindowHandle(int32_t handleType) {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return 0;
        }
        void *handle = Window::GetHandle(static_cast<int>(handleType));
        if (handle == nullptr) {
            return 0;
        }
        return reinterpret_cast<intptr_t>(handle);
    }

    int64_t Graphics::DesktopWidth() {
        EnsureInit();
        if (Graphics::IsActive()) {
            int64_t width = static_cast<int64_t>(MainLoop::RunOnMainThread([]() { return Window::GetMonitorWidth(); }));
            if (width > 0) {
                return width;
            }
        }
        return 1920;
    }

    int64_t Graphics::DesktopHeight() {
        EnsureInit();
        if (Graphics::IsActive()) {
            int64_t height = static_cast<int64_t>(MainLoop::RunOnMainThread([]() { return Window::GetMonitorHeight(); }));
            if (height > 0) {
                return height;
            }
        }
        return 1080;
    }

    int64_t Graphics::DesktopRefreshRate() {
        EnsureInit();
        int rate = MainLoop::RunOnMainThread([]() { return Window::GetMonitorRefreshRate(); });
        if (rate > 0) {
            return rate;
        }
        return 60;
    }

    QBBool Graphics::WindowHasFocus() {
        if (!Graphics::IsActive()) {
            return QBFalse;
        }
        return ToQBBool(MainLoop::RunOnMainThread([]() { return Window::IsFocused(); }));
    }

    QBBool Graphics::ScreenIcon() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return QBFalse;
        }
        return ToQBBool(MainLoop::RunOnMainThread([]() { return Window::IsMinimized(); }));
    }

    void Graphics::MinimizeWindow() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            Window::Minimize();
        } else {
            MainLoop::RunOnMainThread([]() { Window::Minimize(); });
        }
    }

    void Graphics::ScreenClick(int32_t x, int32_t y, std::optional<int32_t> button) {
        if (!Graphics::IsActive()) {
            return;
        }
        int32_t b = button.value_or(1);
        MainLoop::RunOnMainThread([x, y, b]() { Window::ScreenClick(x, y, b); });
    }

    DString Graphics::Title() {
        return DString(GraphicsContext::Instance().GetTitle());
    }

    void Graphics::SetTitle(const DString &title) {
        GraphicsContext::Instance().SetTitle(title.Data());
    }

    void Graphics::MouseHide(bool disable) {
        Input::SetMouseDisabled(disable);
        if (!Graphics::IsActive()) {
            return;
        }
        MainLoop::RunOnMainThread([disable]() {
            Window::HideCursor();
            Window::SetMouseLock(disable);
        });
    }

    void Graphics::MouseShow() {
        MouseShow(std::nullopt);
    }

    void Graphics::MouseShow(std::optional<std::string_view> style) {
        if (!Graphics::IsActive()) {
            Input::SetMouseDisabled(false);
            return;
        }
        std::optional<StandardCursor> selected;
        if (style) {
            const std::string name = String::ToUpper(*style);
            for (const auto &entry : kStandardCursors) {
                if (name == entry.name) {
                    selected = entry.style;
                    break;
                }
            }
            if (!selected) {
                Error::Raise(Error::Code::IllegalFunctionCall);
                return;
            }
        }

        Input::SetMouseDisabled(false);
        MainLoop::RunOnMainThread([selected]() {
            if (selected) {
                Window::SetStandardCursor(*selected);
            }
            Window::SetMouseLock(false);
            Window::ShowCursor();
        });
    }

    void Graphics::MouseCursor(int64_t imageHandle, int32_t hotspotX, int32_t hotspotY) {
        if (!Graphics::IsActive()) {
            return;
        }
        if (imageHandle == 0 || !GraphicsContext::Instance().IsImageHandleValid(imageHandle)) {
            MainLoop::RunOnMainThread([]() { Window::SetStandardCursor(StandardCursor::Arrow); });
            return;
        }

        int64_t mode = GraphicsContext::Instance().GetMode(imageHandle);
        int64_t h32 = imageHandle;
        bool freeTemporary = false;
        if (mode != 32) {
            h32 = GraphicsContext::Instance().CopyImage(imageHandle, 32);
            freeTemporary = true;
        }

        Image &img = GraphicsContext::Instance().GetImage(h32);
        if (img.data == nullptr || img.width <= 0 || img.height <= 0) {
            if (freeTemporary) {
                GraphicsContext::Instance().FreeImage(h32);
            }
            MainLoop::RunOnMainThread([]() { Window::SetStandardCursor(StandardCursor::Arrow); });
            return;
        }

        int width = img.width;
        int height = img.height;
        std::vector<uint32_t> pixels(static_cast<std::size_t>(width * height));
        std::memcpy(pixels.data(), img.data, static_cast<std::size_t>(width * height * 4));

        if (freeTemporary) {
            GraphicsContext::Instance().FreeImage(h32);
        }

        if (MainLoop::IsMainThread()) {
            Window::SetCustomCursor(pixels.data(), width, height, hotspotX, hotspotY);
        } else {
            MainLoop::RunOnMainThread([pixels = std::move(pixels), width, height, hotspotX, hotspotY]() {
                Window::SetCustomCursor(pixels.data(), width, height, hotspotX, hotspotY);
            });
        }
    }

    void Graphics::WindowSizeLimit(bool hasMin, int32_t minW, int32_t minH, bool hasMax, int32_t maxW, int32_t maxH) {
        if (!Graphics::IsActive()) {
            return;
        }
        if (Graphics::IsTextMode()) {
            const int32_t fw = static_cast<int32_t>(Graphics::FontWidth());
            const int32_t fh = static_cast<int32_t>(Graphics::FontHeight());
            if (fw > 0 && fh > 0) {
                if (hasMin) {
                    minW *= fw;
                    minH *= fh;
                }
                if (hasMax) {
                    maxW *= fw;
                    maxH *= fh;
                }
            }
        }
        if (MainLoop::IsMainThread()) {
            Window::SetSizeLimits(hasMin, minW, minH, hasMax, maxW, maxH);
        } else {
            MainLoop::RunOnMainThread([hasMin, minW, minH, hasMax, maxW, maxH]() { Window::SetSizeLimits(hasMin, minW, minH, hasMax, maxW, maxH); });
        }
    }

    void Graphics::SetFullscreen(int32_t mode, int32_t smooth) {
        if (!Graphics::IsActive()) {
            Window::SetFullscreen(mode, smooth);
            return;
        }
        if (MainLoop::IsMainThread()) {
            Window::SetFullscreen(mode, smooth);
        } else {
            MainLoop::RunOnMainThread([mode, smooth]() { Window::SetFullscreen(mode, smooth); });
        }
    }

    void Graphics::AllowFullscreen(int32_t mode, int32_t smooth) {
        MainLoop::RunOnMainThread([mode, smooth]() { Window::SetAllowFullscreen(mode, smooth); });
    }

    void Graphics::RegisterDefaultIcon(const uint8_t *data, std::size_t size) {
        GraphicsContext::Instance().RegisterDefaultIcon(data, size);
    }

    void GraphicsContext::RegisterDefaultIcon(const uint8_t *data, std::size_t size) {
        if (data == nullptr || size == 0) {
            m_defaultIconBytes.clear();
            return;
        }
        m_defaultIconBytes.assign(data, data + size);
        if (Graphics::IsActive() && (m_icon == 0 || m_icon == -1)) {
            ApplyDefaultIcon();
        }
    }

    bool GraphicsContext::HasDefaultIcon() const {
        return !m_defaultIconBytes.empty();
    }

    bool GraphicsContext::ApplyDefaultIcon() {
        if (m_defaultIconBytes.empty()) {
            return false;
        }

        Image decoded{};
        const uint8_t *data = m_defaultIconBytes.data();
        const std::size_t size = m_defaultIconBytes.size();
        if (size >= 4 && data[0] == 0x00 && data[1] == 0x00 && (data[2] == 0x01 || data[2] == 0x02)) {
            decoded = LoadCurIcoImage(data, static_cast<int32_t>(size));
        } else {
            int w = 0;
            int h = 0;
            int ch = 0;
            unsigned char *raw = stbi_load_from_memory(data, static_cast<int>(size), &w, &h, &ch, 4);
            if (raw != nullptr) {
                decoded.data = raw;
                decoded.width = w;
                decoded.height = h;
                decoded.mipmaps = 1;
                decoded.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
                decoded.owner = std::shared_ptr<void>(raw, stbi_image_free);
                ImageSwapRedBlue(decoded);
            }
        }

        if (decoded.data == nullptr || decoded.width <= 0 || decoded.height <= 0) {
            FreeImageData(decoded);
            return false;
        }

        const int w = decoded.width;
        const int h = decoded.height;
        const std::size_t count = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
        std::vector<uint32_t> pixels(count);
        std::memcpy(pixels.data(), decoded.data, count * 4u);
        FreeImageData(decoded);

        if (!Graphics::IsActive()) {
            return true;
        }

        if (MainLoop::IsMainThread()) {
            Window::SetIcon(pixels.data(), w, h, nullptr, 0, 0);
        } else {
            MainLoop::RunOnMainThread([pixels = std::move(pixels), w, h]() { Window::SetIcon(pixels.data(), w, h, nullptr, 0, 0); });
        }
        return true;
    }

    void Graphics::SetIcon(int64_t handle, int64_t smallHandle) {
        GraphicsContext &gc = GraphicsContext::Instance();
        gc.SetIcon(handle);

        if (!Graphics::IsActive()) {
            return;
        }

        if (handle == -1 && smallHandle == -1) {
            if (gc.HasDefaultIcon() && gc.ApplyDefaultIcon()) {
                return;
            }
            if (MainLoop::IsMainThread()) {
                Window::ResetIcon();
            } else {
                MainLoop::RunOnMainThread([]() { Window::ResetIcon(); });
            }
            return;
        }

        auto extractBgra = [&](int64_t imgHandle, std::vector<uint32_t> &outPixels, int &outW, int &outH) -> bool {
            if (imgHandle == -1) {
                return false;
            }
            if (imgHandle != 0 && !gc.IsImageHandleValid(imgHandle)) {
                Error::Raise(Error::Code::InvalidHandle);
                return false;
            }
            if (gc.IsTextMode(imgHandle)) {
                Image rendered = gc.RenderTextSurface(imgHandle, outW, outH);
                if (rendered.data != nullptr && outW > 0 && outH > 0) {
                    const std::size_t count = static_cast<std::size_t>(outW) * static_cast<std::size_t>(outH);
                    outPixels.resize(count);
                    std::memcpy(outPixels.data(), rendered.data, count * 4u);
                    FreeImageData(rendered);
                    return true;
                }
                if (rendered.data != nullptr) {
                    FreeImageData(rendered);
                }
                return false;
            }

            const int64_t mode = gc.GetMode(imgHandle);
            int64_t h32 = imgHandle;
            bool freeTemp = false;
            if (mode != 32) {
                h32 = gc.CopyImage(imgHandle, 32);
                freeTemp = true;
            }
            Image &img = gc.GetImage(h32);
            bool ok = false;
            if (img.data != nullptr && img.width > 0 && img.height > 0) {
                outW = img.width;
                outH = img.height;
                const std::size_t count = static_cast<std::size_t>(outW) * static_cast<std::size_t>(outH);
                outPixels.resize(count);
                std::memcpy(outPixels.data(), img.data, count * 4u);
                ok = true;
            }
            if (freeTemp) {
                gc.FreeImage(h32);
            }
            return ok;
        };

        std::vector<uint32_t> bigPixels;
        std::vector<uint32_t> smallPixels;
        int bigW = 0;
        int bigH = 0;
        int smallW = 0;
        int smallH = 0;

        const bool hasBig = extractBgra(handle, bigPixels, bigW, bigH);
        const bool hasSmall = extractBgra(smallHandle, smallPixels, smallW, smallH);
        if (!hasBig && !hasSmall) {
            if (MainLoop::IsMainThread()) {
                Window::ResetIcon();
            } else {
                MainLoop::RunOnMainThread([]() { Window::ResetIcon(); });
            }
            return;
        }
        if (!hasBig) {
            bigPixels = smallPixels;
            bigW = smallW;
            bigH = smallH;
        }

        if (MainLoop::IsMainThread()) {
            Window::SetIcon(bigPixels.data(), bigW, bigH, hasSmall ? smallPixels.data() : nullptr, smallW, smallH);
        } else {
            MainLoop::RunOnMainThread([bigPixels = std::move(bigPixels), smallPixels = std::move(smallPixels), bigW, bigH, smallW, smallH, hasSmall]() {
                Window::SetIcon(bigPixels.data(), bigW, bigH, hasSmall ? smallPixels.data() : nullptr, smallW, smallH);
            });
        }
    }

    void Graphics::ScreenMove(int32_t x, int32_t y) {
        EnsureInit();
        if (!Graphics::IsActive())
            Error::Raise(Error::Code::IllegalFunctionCall);
        MainLoop::RunOnMainThread([&]() { Window::ScreenMove(x, y); });
    }

    void Graphics::ScreenMoveMiddle() {
        EnsureInit();
        if (!Graphics::IsActive())
            Error::Raise(Error::Code::IllegalFunctionCall);
        MainLoop::RunOnMainThread([&]() { Window::ScreenMoveMiddle(); });
    }

    void Graphics::ScreenPrint(const DString &text) {
        MainLoop::RunOnMainThread([&]() { Window::ScreenPrint(text); });
    }

    int64_t Graphics::ScreenImage(std::optional<int32_t> x1, std::optional<int32_t> y1, std::optional<int32_t> x2, std::optional<int32_t> y2) {
        int left = 0;
        int top = 0;
        int right = Graphics::DesktopWidth();
        int bottom = Graphics::DesktopHeight();

        if (x1.has_value() && y1.has_value() && x2.has_value() && y2.has_value()) {
            left = std::min(x1.value(), x2.value());
            top = std::min(y1.value(), y2.value());
            right = std::max(x1.value(), x2.value()) + 1;
            bottom = std::max(y1.value(), y2.value()) + 1;
        }

        int width = right - left;
        int height = bottom - top;

        if (width <= 0 || height <= 0) {
            return -1; // invalid image handle
        }

        Image img{};
        MainLoop::RunOnMainThread([&] { img = Window::ScreenImage(left, top, width, height); });

        if (!img.data) {
            return -1;
        }

        int64_t handle = GraphicsContext::Instance().NewImageFromRenderer(img, 32);
        return handle;
    }
} // namespace QBX
