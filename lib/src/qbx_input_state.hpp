#pragma once

#include "qbx_string.hpp"

#include <array>
#include <cstdint>
#include <mutex>
#include <queue>

namespace QBC {

    class InputState {
      public:
        // Poll input state. Must be called on the main thread after
        // PollInputEvents() so the keyboard/mouse queues are up to date.
        static void Poll();

        // Mouse position and wheel.
        static int32_t MouseX();
        static int32_t MouseY();
        static int32_t MouseWheel();

        // button is 1 (left), 2 (right), or 3 (middle). Returns -1 if down, 0 otherwise.
        static int32_t MouseButton(int32_t button);

        // Returns -1 if a mouse event is queued, 0 otherwise. Pops the event and updates
        // the cached mouse state (position, buttons, wheel).
        static int32_t MouseInput();

        // Returns -1 if a window-resize event is pending, 0 otherwise. Pops the event.
        static int32_t Resize();
        static int32_t ResizeWidth();
        static int32_t ResizeHeight();

        // Returns the next key code from the key-hit queue, or 0 if empty.
        static int32_t KeyHit();

        // Returns -1 if the given key is currently held, 0 otherwise.
        static int32_t KeyDown(int32_t key);

        // Returns the next Unicode code point from the character queue, or 0 if empty.
        static int32_t CharPressed();

      private:
        static std::mutex s_mutex;

        static int32_t s_mouseX;
        static int32_t s_mouseY;
        static int32_t s_mouseWheel;
        static std::array<int32_t, 3> s_mouseButtons;

        static std::queue<int32_t> s_keyHits;
        static std::queue<int32_t> s_charQueue;
        static std::array<bool, 512> s_keys;
    };

    // Runtime callable wrappers used by generated BASIC code.
    namespace Input {

        DString Inkey();
        int32_t MouseX();
        int32_t MouseY();
        int32_t MouseWheel();
        int32_t KeyHit();
        int32_t KeyDown(int32_t key);
        int32_t MouseButton(int32_t button);

        int32_t MouseInput();
        int32_t Resize();
        int32_t ResizeWidth();
        int32_t ResizeHeight();

    } // namespace Input

} // namespace QBC
