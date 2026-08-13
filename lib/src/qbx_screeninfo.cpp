#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_graphics_context.hpp"
#include "qbx_mainloop.hpp"

#include "../external/raylib/include/raylib.h"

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
        return static_cast<int64_t>(GetWindowPosition().x);
    }

    int64_t Graphics::ScreenY() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return 0;
        }
        return static_cast<int64_t>(GetWindowPosition().y);
    }

    int64_t Graphics::WindowHandle() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return 0;
        }
        void *handle = GetWindowHandle();
        if (handle == nullptr) {
            return 0;
        }
        return static_cast<int64_t>(reinterpret_cast<intptr_t>(handle));
    }

    int64_t Graphics::DesktopWidth() {
        EnsureInit();
        if (Graphics::IsActive()) {
            int64_t width = static_cast<int64_t>(GetMonitorWidth(0));
            if (width > 0) {
                return width;
            }
        }
        return 1920;
    }

    int64_t Graphics::DesktopHeight() {
        EnsureInit();
        if (Graphics::IsActive()) {
            int64_t height = static_cast<int64_t>(GetMonitorHeight(0));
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
        return ToQBBool(IsWindowFocused());
    }

    QBBool Graphics::ScreenIcon() {
        EnsureInit();
        if (!Graphics::IsActive()) {
            return QBFalse;
        }
        return ToQBBool(IsWindowMinimized());
    }

    DString Graphics::Title() {
        return DString(GraphicsContext::Instance().GetTitle());
    }

    void Graphics::SetTitle(const DString &title) {
        GraphicsContext::Instance().SetTitle(title.Data());
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            SetWindowTitle(GraphicsContext::Instance().GetTitle().c_str());
        } else {
            MainLoop::RunOnMainThread([title = GraphicsContext::Instance().GetTitle()]() { SetWindowTitle(title.c_str()); });
        }
    }

    void Graphics::MouseHide() {
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            HideCursor();
        } else {
            MainLoop::RunOnMainThread([]() { HideCursor(); });
        }
    }

    void Graphics::MouseShow() {
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            ShowCursor();
        } else {
            MainLoop::RunOnMainThread([]() { ShowCursor(); });
        }
    }

    void Graphics::SetIcon(int64_t handle) {
        (void)handle;
        // Icon images are not supported in this slice; _SCREENICON remains 0.
    }

} // namespace QBX
