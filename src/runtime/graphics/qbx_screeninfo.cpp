#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_input_state.hpp"
#include "qbx_mainloop.hpp"
#include "window/qbx_window.hpp"

#include <cstdint>
#include <cstring>
#include <vector>

namespace QBX {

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
        return static_cast<int64_t>(Window::Position().x);
    }

    int64_t Graphics::ScreenY() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return static_cast<int64_t>(Window::Position().y);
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
            int64_t width = static_cast<int64_t>(Window::GetMonitorWidth());
            if (width > 0) {
                return width;
            }
        }
        return 1920;
    }

    int64_t Graphics::DesktopHeight() {
        EnsureInit();
        if (Graphics::IsActive()) {
            int64_t height = static_cast<int64_t>(Window::GetMonitorHeight());
            if (height > 0) {
                return height;
            }
        }
        return 1080;
    }

    int64_t Graphics::DesktopRefreshRate() {
        EnsureInit();
        int rate = Window::GetMonitorRefreshRate();
        if (rate > 0) {
            return rate;
        }
        return 60;
    }

    QBBool Graphics::WindowHasFocus() {
        if (!Graphics::IsActive()) {
            return QBFalse;
        }
        return ToQBBool(Window::IsFocused());
    }

    QBBool Graphics::ScreenIcon() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return QBFalse;
        }
        return ToQBBool(Window::IsMinimized());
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
        Window::ScreenClick(x, y, b);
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
        if (MainLoop::IsMainThread()) {
            if (disable) {
                Window::SetMouseLock(true);
            } else {
                Window::HideCursor();
            }
        } else {
            MainLoop::RunOnMainThread([disable]() {
                if (disable) {
                    Window::SetMouseLock(true);
                } else {
                    Window::HideCursor();
                }
            });
        }
    }

    void Graphics::MouseShow() {
        Input::SetMouseDisabled(false);
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            Window::SetMouseLock(false);
            Window::ShowCursor();
        } else {
            MainLoop::RunOnMainThread([]() {
                Window::SetMouseLock(false);
                Window::ShowCursor();
            });
        }
    }

    void Graphics::MouseCursor(int64_t imageHandle, int32_t hotspotX, int32_t hotspotY) {
        if (!Graphics::IsActive()) {
            return;
        }
        if (imageHandle == 0 || !GraphicsContext::Instance().IsImageHandleValid(imageHandle)) {
            if (MainLoop::IsMainThread()) {
                Window::ResetCustomCursor();
            } else {
                MainLoop::RunOnMainThread([]() { Window::ResetCustomCursor(); });
            }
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
            if (MainLoop::IsMainThread()) {
                Window::ResetCustomCursor();
            } else {
                MainLoop::RunOnMainThread([]() { Window::ResetCustomCursor(); });
            }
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

    void Graphics::SetIcon(int64_t handle, int64_t smallHandle) {
        (void)handle;
        (void)smallHandle;
        // Icon images are not supported in this slice; _SCREENICON remains 0.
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
