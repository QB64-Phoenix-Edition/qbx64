#include "qbx_input_state.hpp"
#include "qbx_graphics.hpp"

#include "../external/raylib/include/raylib.h"

#include <algorithm>

namespace QBX {

    namespace {

        struct MouseEvent {
            int64_t x = 0;
            int64_t y = 0;
            int64_t wheel = 0;
            std::array<int32_t, 3> buttons{};
        };

    } // namespace

    std::mutex InputState::s_mutex;
    int64_t InputState::s_mouseX = 0;
    int64_t InputState::s_mouseY = 0;
    int64_t InputState::s_mouseWheel = 0;
    std::array<int32_t, 3> InputState::s_mouseButtons{};
    std::queue<int32_t> InputState::s_keyHits;
    std::queue<int32_t> InputState::s_charQueue;
    std::array<bool, 512> InputState::s_keys{};

    std::queue<MouseEvent> s_mouseEvents;
    MouseEvent s_lastMouseState{};
    bool s_resizePending = false;
    int64_t s_resizeWidth = 0;
    int64_t s_resizeHeight = 0;

    void InputState::Poll() {
        std::lock_guard<std::mutex> lock(s_mutex);

        Vector2 mouse = GetMousePosition();
        const int64_t mouseX = static_cast<int64_t>(mouse.x);
        const int64_t mouseY = static_cast<int64_t>(mouse.y);
        const int64_t wheel = static_cast<int64_t>(GetMouseWheelMove());
        std::array<int32_t, 3> buttons = {
            IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? -1 : 0,
            IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ? -1 : 0,
            IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ? -1 : 0,
        };

        if (mouseX != s_lastMouseState.x || mouseY != s_lastMouseState.y || wheel != 0 || buttons != s_lastMouseState.buttons) {
            MouseEvent ev;
            ev.x = mouseX;
            ev.y = mouseY;
            ev.wheel = wheel;
            ev.buttons = buttons;
            if (s_mouseEvents.size() < 256) {
                s_mouseEvents.push(ev);
            }
            s_lastMouseState = ev;
        }

        if (IsWindowResized()) {
            s_resizePending = true;
            s_resizeWidth = static_cast<int64_t>(GetScreenWidth());
            s_resizeHeight = static_cast<int64_t>(GetScreenHeight());
        }

        int32_t key;
        while ((key = GetKeyPressed()) != 0) {
            if (s_keyHits.size() < 256) {
                s_keyHits.push(key);
            }
        }

        int32_t ch;
        while ((ch = GetCharPressed()) != 0) {
            if (s_charQueue.size() < 256) {
                s_charQueue.push(ch);
            }
        }

        for (std::size_t i = 0; i < s_keys.size(); ++i) {
            s_keys[i] = IsKeyDown(static_cast<int>(i)) != 0;
        }
    }

    int64_t InputState::MouseX() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseX;
    }

    int64_t InputState::MouseY() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseY;
    }

    int64_t InputState::MouseWheel() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseWheel;
    }

    int32_t InputState::MouseButton(int32_t button) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (button < 1 || button > 3) {
            return 0;
        }
        return s_mouseButtons[static_cast<std::size_t>(button - 1)];
    }

    int32_t InputState::MouseInput() {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (s_mouseEvents.empty()) {
            return 0;
        }
        MouseEvent ev = s_mouseEvents.front();
        s_mouseEvents.pop();
        s_mouseX = ev.x;
        s_mouseY = ev.y;
        s_mouseWheel = ev.wheel;
        s_mouseButtons = ev.buttons;
        return -1;
    }

    int32_t InputState::Resize() {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (!s_resizePending) {
            return 0;
        }
        s_resizePending = false;
        return -1;
    }

    int64_t InputState::ResizeWidth() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_resizeWidth;
    }

    int64_t InputState::ResizeHeight() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_resizeHeight;
    }

    int32_t InputState::KeyHit() {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (s_keyHits.empty()) {
            return 0;
        }
        int32_t key = s_keyHits.front();
        s_keyHits.pop();
        return key;
    }

    int32_t InputState::KeyDown(int32_t key) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (key < 0 || key >= static_cast<int32_t>(s_keys.size())) {
            return 0;
        }
        return s_keys[static_cast<std::size_t>(key)] ? -1 : 0;
    }

    int32_t InputState::CharPressed() {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (s_charQueue.empty()) {
            return 0;
        }
        int32_t ch = s_charQueue.front();
        s_charQueue.pop();
        return ch;
    }

    namespace Input {

        int64_t MouseX() {
            int64_t x = InputState::MouseX();
            if (Graphics::IsActive() && Graphics::IsTextMode()) {
                const int64_t fw = Graphics::FontWidth();
                if (fw > 0) {
                    x = 1 + (x / fw);
                }
            }
            return x;
        }

        int64_t MouseY() {
            int64_t y = InputState::MouseY();
            if (Graphics::IsActive() && Graphics::IsTextMode()) {
                const int64_t fh = Graphics::FontHeight();
                if (fh > 0) {
                    y = 1 + (y / fh);
                }
            }
            return y;
        }

        int64_t MouseWheel() {
            return InputState::MouseWheel();
        }

        int32_t KeyHit() {
            return InputState::KeyHit();
        }

        int32_t KeyDown(int32_t key) {
            return InputState::KeyDown(key);
        }

        int32_t MouseButton(int32_t button) {
            return InputState::MouseButton(button);
        }

        int32_t MouseInput() {
            return InputState::MouseInput();
        }

        int32_t Resize() {
            return InputState::Resize();
        }

        int64_t ResizeWidth() {
            return InputState::ResizeWidth();
        }

        int64_t ResizeHeight() {
            return InputState::ResizeHeight();
        }

    } // namespace Input

} // namespace QBX
