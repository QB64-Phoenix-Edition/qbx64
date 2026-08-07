#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_mainloop.hpp"

#include "../raylib/include/raylib.h"

#include <cstdint>

namespace QBC {

    int64_t Graphics::ScreenExists() {
        EnsureInit();
        return m_active.load() ? -1 : 0;
    }

    int64_t Graphics::ScreenX() {
        EnsureInit();
        if (!m_active.load()) {
            Error::Raise(Error::IllegalFunctionCall);
            return 0;
        }
        return static_cast<int64_t>(GetWindowPosition().x);
    }

    int64_t Graphics::ScreenY() {
        EnsureInit();
        if (!m_active.load()) {
            Error::Raise(Error::IllegalFunctionCall);
            return 0;
        }
        return static_cast<int64_t>(GetWindowPosition().y);
    }

    int64_t Graphics::WindowHandle() {
        EnsureInit();
        if (!m_active.load()) {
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
        if (m_active.load()) {
            int64_t width = static_cast<int64_t>(GetMonitorWidth(0));
            if (width > 0) {
                return width;
            }
        }
        return 1920;
    }

    int64_t Graphics::DesktopHeight() {
        EnsureInit();
        if (m_active.load()) {
            int64_t height = static_cast<int64_t>(GetMonitorHeight(0));
            if (height > 0) {
                return height;
            }
        }
        return 1080;
    }

    int64_t Graphics::WindowHasFocus() {
        if (!m_active.load()) {
            return 0;
        }
        return IsWindowFocused() ? -1 : 0;
    }

    int64_t Graphics::ScreenIcon() {
        EnsureInit();
        return m_icon;
    }

    DString Graphics::Title() {
        return DString(m_title);
    }

    void Graphics::SetTitle(const DString &title) {
        m_title = title.Data();
        if (!m_active.load()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            SetWindowTitle(m_title.c_str());
        } else {
            MainLoop::RunOnMainThread([title = m_title]() { SetWindowTitle(title.c_str()); });
        }
    }

    void Graphics::MouseHide() {
        if (!m_active.load()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            HideCursor();
        } else {
            MainLoop::RunOnMainThread([]() { HideCursor(); });
        }
    }

    void Graphics::MouseShow() {
        if (!m_active.load()) {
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

} // namespace QBC
