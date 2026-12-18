#pragma once

#include "math/qbx_boolean.hpp"
#include "string/qbx_string.hpp"

#include <array>
#include <bitset>
#include <cstdint>
#include <mutex>
#include <queue>

namespace QBX {

    constexpr std::size_t KeyStateCount = 131072;
    constexpr std::size_t KeyboardButtonCount = 512;

    class InputState {
      public:
        // Poll input state. Must be called on the main thread after
        // PollInputEvents() so the keyboard/mouse queues are up to date.
        static void Poll();

        // Mouse position, movement, and wheel.
        static int64_t MouseX();
        static int64_t MouseY();
        static double MouseMovementX();
        static double MouseMovementY();
        static double MouseWheel(int32_t axis = 0);
        static int32_t MouseHidden();
        static QBBool MouseDisabled();
        static void SetMouseDisabled(bool disabled);
        static void MouseMove(double x, double y);

        // button is 1 (left), 2 (right), or 3 (middle). Returns -1 if down, 0 otherwise.
        static QBBool MouseButton(int32_t button);

        // Returns -1 if a mouse event is queued, 0 otherwise. Pops the event and updates
        // the cached mouse state (position, buttons, wheel).
        static QBBool MouseInput();

        // Returns -1 if a window-resize event is pending, 0 otherwise. Pops the event.
        static QBBool Resize();
        static int64_t ResizeWidth();
        static int64_t ResizeHeight();
        static void ResetResizeBaseline(int64_t width = -1, int64_t height = -1);

        // Returns the next key code from the key-hit queue, or 0 if empty.
        static int32_t KeyHit();

        // Returns -1 if the given key is currently held, 0 otherwise.
        static QBBool KeyDown(int32_t key);
        static int16_t Inp(int32_t port);

        // Clears input buffers. 0: all, 1: INKEY$, 2: _KEYHIT, 3: console/INP(&H60).
        static void KeyClear(int32_t buffer = 0);

        // Returns the next Unicode code point from the character queue, or 0 if empty.
        static int32_t CharPressed();
        // Returns next INKEY$ string (1 byte ASCII/UTF-8 or 2-byte NUL+scanCode), or empty if none.
        static DString Inkey();
        // Returns true without consuming queued events when keyboard input is waiting.
        static bool HasPendingKey();

        // Controller / device input family.
        static int32_t Devices();
        static DString DeviceName(int32_t device);
        static int32_t LastAxis(int32_t device);
        static int32_t LastButton(int32_t device);
        static int32_t LastWheel(int32_t device);

        // With no argument: returns the next active device number, or 0 if none.
        // With a device number: returns -1 if that device is currently active, 0 otherwise.
        // Both forms set the current device used by the _AXIS / _BUTTON / _WHEEL reads.
        static int32_t DeviceInput();
        static QBBool DeviceInput(int32_t device);

        // Read controls from the current device selected by _DEVICEINPUT.
        // _AXIS returns a DOUBLE value from -1 to 1, 0 being centered.
        static double Axis(int32_t axis);
        static QBBool Button(int32_t button);
        static int32_t ButtonChange(int32_t button);
        static int32_t Wheel(int32_t wheel);

        // QuickBASIC / QB64-PE STICK / STRIG joystick functions & ON STRIG event trapping.
        static int32_t Stick(int32_t n, int32_t axisGroup = 1, bool hasAxisGroup = false);
        static int32_t Strig(int32_t n, int32_t controller = 1, bool hasController = false);
        static void StrigControl(int32_t n, int32_t mode); // mode: 0=OFF, 1=ON, 2=STOP
        static void SetStrigHandler(int32_t n, int64_t (*handler)());

        struct StrigInvocation {
            int64_t (*handler)() = nullptr;
            int64_t index = 0;
        };

        static StrigInvocation StrigTryFire();
        static void StrigEndHandler(int64_t index);

      private:
        static std::mutex s_mutex;

        static int64_t s_mouseX;
        static int64_t s_mouseY;
        static double s_mouseWheel;
        static double s_mouseHWheel;
        static std::array<int32_t, 3> s_mouseButtons;

        static std::queue<int32_t> s_keyHits;
        static std::queue<int32_t> s_charQueue;
        static std::queue<std::string> s_inkeyQueue;
        static std::bitset<KeyStateCount> s_keys;
        static std::bitset<KeyboardButtonCount> s_keyboardButtons;
    };

    // Runtime callable wrappers used by generated BASIC code.
    namespace Input {

        DString Inkey();
        int64_t MouseX();
        int64_t MouseY();
        double MouseMovementX();
        double MouseMovementY();
        double MouseWheel(int32_t axis = 0);
        int32_t MouseHidden();
        QBBool MouseDisabled();
        void SetMouseDisabled(bool disabled);
        void MouseMove(double x, double y);
        int32_t KeyHit();
        QBBool KeyDown(int32_t key);
        int16_t Inp(int32_t port);
        void KeyClear(int32_t buffer = 0);
        QBBool MouseButton(int32_t button);

        QBBool MouseInput();
        QBBool Resize();
        int64_t ResizeWidth();
        int64_t ResizeHeight();

        int32_t Devices();
        DString DeviceName(int32_t device);
        int32_t LastAxis(int32_t device);
        int32_t LastButton(int32_t device);
        int32_t LastWheel(int32_t device);
        int32_t DeviceInput();
        QBBool DeviceInput(int32_t device);
        double Axis(int32_t axis);
        QBBool Button(int32_t button);
        int32_t ButtonChange(int32_t button);
        int32_t Wheel(int32_t wheel);
        int32_t Stick(int32_t n, int32_t axisGroup = 1, bool hasAxisGroup = false);
        int32_t Strig(int32_t n, int32_t controller = 1, bool hasController = false);
        void StrigControl(int32_t n, int32_t mode);
        void SetStrigHandler(int32_t n, int64_t (*handler)());

        QBBool CapsLock();
        void SetCapsLock(int32_t mode);
        QBBool NumLock();
        void SetNumLock(int32_t mode);
        QBBool ScrollLock();
        void SetScrollLock(int32_t mode);

    } // namespace Input

} // namespace QBX
