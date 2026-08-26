#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_mainloop.hpp"
#include "window/qbx_window.hpp"

#include <cstdint>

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

    int64_t Graphics::WindowHandle() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return 0;
        }
        void *handle = Window::GetHandle();
        if (handle == nullptr) {
            return 0;
        }
        return static_cast<int64_t>(reinterpret_cast<intptr_t>(handle));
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

    void Graphics::MouseHide() {
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            Window::HideCursor();
        } else {
            MainLoop::RunOnMainThread([]() { Window::HideCursor(); });
        }
    }

    void Graphics::MouseShow() {
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            Window::ShowCursor();
        } else {
            MainLoop::RunOnMainThread([]() { Window::ShowCursor(); });
        }
    }

    void Graphics::SetIcon(int64_t handle, int64_t smallHandle) {
        (void)handle;
        (void)smallHandle;
        // Icon images are not supported in this slice; _SCREENICON remains 0.
    }

} // namespace QBX
