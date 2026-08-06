#include "qbx_input_state.hpp"

#include "../raylib/include/raylib.h"

#include <algorithm>

namespace QBC {

    std::mutex InputState::s_mutex;
    int32_t InputState::s_mouseX = 0;
    int32_t InputState::s_mouseY = 0;
    int32_t InputState::s_mouseWheel = 0;
    std::array<int32_t, 3> InputState::s_mouseButtons{};
    std::queue<int32_t> InputState::s_keyHits;
    std::queue<int32_t> InputState::s_charQueue;
    std::array<bool, 512> InputState::s_keys{};

    void InputState::Poll() {
        std::lock_guard<std::mutex> lock(s_mutex);

        Vector2 mouse = GetMousePosition();
        s_mouseX = static_cast<int32_t>(mouse.x);
        s_mouseY = static_cast<int32_t>(mouse.y);
        s_mouseWheel = static_cast<int32_t>(GetMouseWheelMove());

        s_mouseButtons[0] = IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? -1 : 0;
        s_mouseButtons[1] = IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ? -1 : 0;
        s_mouseButtons[2] = IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ? -1 : 0;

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

    int32_t InputState::MouseX() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseX;
    }

    int32_t InputState::MouseY() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseY;
    }

    int32_t InputState::MouseWheel() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseWheel;
    }

    int32_t InputState::MouseButton(int32_t button) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (button < 1 || button > 3) {
            return 0;
        }
        return s_mouseButtons[button - 1];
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

        int32_t MouseX() {
            return InputState::MouseX();
        }

        int32_t MouseY() {
            return InputState::MouseY();
        }

        int32_t MouseWheel() {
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

    } // namespace Input

} // namespace QBC
