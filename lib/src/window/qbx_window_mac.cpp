#include "qbx_window.hpp"

#if defined(__APPLE__)

// macOS Cocoa window backend placeholder.  This compiles and links so that
// non-Linux builds do not fail, but graphics initialization will report an
// error until a native Cocoa backend is implemented.

#include <string>

namespace QBX {
namespace Window {

    bool Initialize(int /*width*/, int /*height*/, const std::string & /*title*/, bool /*hidden*/, bool /*resizable*/) {
        return false;
    }

    bool IsInitialized() {
        return false;
    }

    void Shutdown() {}

    bool ShouldClose() {
        return false;
    }

    void SetShouldClose(bool /*value*/) {}

    void PollEvents() {}

    void SwapBuffers() {}

    Vec2 Size() { return {}; }
    Vec2 Position() { return {}; }

    void SetPosition(int /*x*/, int /*y*/) {}
    void SetSize(int /*width*/, int /*height*/) {}
    void SetTitle(const std::string & /*title*/) {}

    void Show() {}
    void Hide() {}

    void SetResizable(bool /*resizable*/) {}

    bool IsFocused() { return false; }
    bool IsMinimized() { return false; }

    void HideCursor() {}
    void ShowCursor() {}

    int GetMonitorWidth() { return 1920; }
    int GetMonitorHeight() { return 1080; }

    void *GetHandle() { return nullptr; }

    void *GetProcAddress(const char * /*name*/) { return nullptr; }

    bool IsKeyDown(int /*key*/) { return false; }
    bool IsKeyPressed(int /*key*/) { return false; }
    int GetKeyPressed() { return 0; }
    int GetCharPressed() { return 0; }

    Vec2 GetMousePosition() { return {}; }
    float GetMouseWheelMove() { return 0.0f; }
    bool IsMouseButtonDown(int /*button*/) { return false; }
    bool IsMouseButtonPressed(int /*button*/) { return false; }
    bool IsMouseButtonReleased(int /*button*/) { return false; }

    bool IsGamepadAvailable(int /*gamepad*/) { return false; }
    const char *GetGamepadName(int /*gamepad*/) { return nullptr; }
    bool IsGamepadButtonDown(int /*gamepad*/, int /*button*/) { return false; }
    float GetGamepadAxisMovement(int /*gamepad*/, int /*axis*/) { return 0.0f; }
    int GetGamepadButtonPressed() { return 0; }

} // namespace Window
} // namespace QBX

#endif // defined(__APPLE__)
