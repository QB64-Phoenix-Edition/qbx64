#include "qbx_input_state.hpp"
#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"
#include "qbx_mainloop.hpp"
#include "window/qbx_window.hpp"

#ifdef _WIN32
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    define Rectangle GdiRectangle
#    include <windows.h>
#    undef Rectangle
#endif

#include <algorithm>
#include <string>

namespace QBX {

    namespace {

        struct MouseEvent {
            int64_t x = 0;
            int64_t y = 0;
            double movementX = 0.0;
            double movementY = 0.0;
            double wheel = 0.0;
            double hwheel = 0.0;
            std::array<int32_t, 3> buttons{};
        };

        constexpr std::size_t MaxGamepads = 4;
        constexpr std::size_t MaxGamepadButtons = 32;
        constexpr std::size_t MaxGamepadAxes = 8;
        constexpr std::size_t MouseButtonCount = 3;
        constexpr std::size_t MouseWheelCount = 3;
        constexpr float AxisDeadzone = 0.01f;

    } // namespace

    std::mutex InputState::s_mutex;
    int64_t InputState::s_mouseX = 0;
    int64_t InputState::s_mouseY = 0;
    double s_mouseMovementX = 0.0;
    double s_mouseMovementY = 0.0;
    double InputState::s_mouseWheel = 0.0;
    double InputState::s_mouseHWheel = 0.0;
    static bool s_mouseDisabled = false;
    std::array<int32_t, 3> InputState::s_mouseButtons{};
    std::queue<int32_t> InputState::s_keyHits;
    std::queue<int32_t> InputState::s_charQueue;
    std::bitset<Window::KeyStateCount> InputState::s_keys{};
    static_assert(QBX::KeyboardButtonCount == Window::KeyboardButtonCount, "Keyboard button count mismatch");
    std::bitset<KeyboardButtonCount> InputState::s_keyboardButtons{};

    std::queue<MouseEvent> s_mouseEvents;
    MouseEvent s_lastMouseState{};
    bool s_resizePending = false;
    int64_t s_resizeWidth = 0;
    int64_t s_resizeHeight = 0;
    int64_t s_prevWindowWidth = -1;
    int64_t s_prevWindowHeight = -1;
    int64_t s_suppressResizeWidth = -1;
    int64_t s_suppressResizeHeight = -1;

    // Extended device state.
    namespace {

        std::array<bool, Window::KeyboardButtonCount> s_prevKeyboardButtons{};
        std::array<int32_t, Window::KeyboardButtonCount> s_keyboardButtonChanges{};

        std::array<int32_t, MouseButtonCount> s_prevMouseButtons{};
        std::array<int32_t, MouseButtonCount> s_mouseButtonChanges{};

        std::array<std::array<bool, MaxGamepadButtons>, MaxGamepads> s_gamepadButtons{};
        std::array<std::array<bool, MaxGamepadButtons>, MaxGamepads> s_gamepadPrevButtons{};
        std::array<std::array<int32_t, MaxGamepadButtons>, MaxGamepads> s_gamepadButtonChanges{};
        std::array<std::array<float, MaxGamepadAxes>, MaxGamepads> s_gamepadAxes{};
        std::array<std::array<float, MaxGamepadAxes>, MaxGamepads> s_gamepadPrevAxes{};

        std::array<bool, 2 + MaxGamepads + 1> s_deviceActive{};
        int32_t s_currentDevice = 0;

        int32_t CountGamepads() {
            int32_t count = 0;
            for (std::size_t i = 0; i < MaxGamepads; ++i) {
                if (Window::IsGamepadAvailable(static_cast<int>(i))) {
                    ++count;
                }
            }
            return count;
        }

        int32_t GamepadIndexForDevice(int32_t device) {
            if (device < 3) {
                return -1;
            }
            const int32_t target = device - 3;
            int32_t seen = 0;
            for (std::size_t i = 0; i < MaxGamepads; ++i) {
                if (Window::IsGamepadAvailable(static_cast<int>(i))) {
                    if (seen == target) {
                        return static_cast<int32_t>(i);
                    }
                    ++seen;
                }
            }
            return -1;
        }

        int32_t DeviceNumberForGamepad(int32_t gamepad) {
            if (gamepad < 0 || static_cast<std::size_t>(gamepad) >= MaxGamepads || !Window::IsGamepadAvailable(gamepad)) {
                return 0;
            }
            int32_t device = 3;
            for (int32_t i = 0; i < gamepad; ++i) {
                if (Window::IsGamepadAvailable(i)) {
                    ++device;
                }
            }
            return device;
        }

        int32_t TotalDevices() {
            return 2 + CountGamepads();
        }

        int32_t GamepadButtonCount(int32_t gamepad) {
            (void)gamepad;
            return 0; // Gamepads are not currently supported.
        }

        int32_t GamepadAxisCount(int32_t gamepad) {
            (void)gamepad;
            return 0; // Gamepads are not currently supported.
        }

        float NormalizedMouseAxis(int64_t pixel, int64_t size) {
            if (size <= 0) {
                return 0.0f;
            }
            const float center = static_cast<float>(size) * 0.5f;
            return (static_cast<float>(pixel) - center) / center;
        }

    } // namespace

    void InputState::Poll() {
        std::lock_guard<std::mutex> lock(s_mutex);

        // Keyboard state and change detection (1..512 AT Set-1 scancode buttons for device 1;
        // s_keys retains decoded keycodes for _KEYDOWN).
        Window::GetKeysDown(s_keys);
        Window::GetKeyboardButtonsDown(s_keyboardButtons);
        for (std::size_t i = 0; i < Window::KeyboardButtonCount; ++i) {
            const bool down = s_keyboardButtons.test(i);
            if (down != s_prevKeyboardButtons[i]) {
                s_prevKeyboardButtons[i] = down;
                s_keyboardButtonChanges[i] = down ? -1 : 1;
                s_deviceActive[1] = true;
            }
        }

        int32_t key;
        while ((key = Window::GetKeyPressed()) != 0) {
            if (s_keyHits.size() < 256) {
                s_keyHits.push(key);
            }
        }

        int32_t ch;
        while ((ch = Window::GetCharPressed()) != 0) {
            if (s_charQueue.size() < 256) {
                s_charQueue.push(ch);
            }
        }

        // Mouse state and change detection.
        Window::Vec2 mouse = Window::GetMousePosition();
        const int64_t mouseX = static_cast<int64_t>(mouse.x);
        const int64_t mouseY = static_cast<int64_t>(mouse.y);
        const double wheel = static_cast<double>(Window::GetMouseWheelMove(0));
        const double hwheel = static_cast<double>(Window::GetMouseWheelMove(1));
        std::array<int32_t, 3> buttons = {
            ToQBBool(Window::IsMouseButtonDown(Window::MouseButtonLeft)),
            ToQBBool(Window::IsMouseButtonDown(Window::MouseButtonRight)),
            ToQBBool(Window::IsMouseButtonDown(Window::MouseButtonMiddle)),
        };

        for (std::size_t i = 0; i < buttons.size(); ++i) {
            if (buttons[i] != s_prevMouseButtons[i]) {
                s_mouseButtonChanges[i] = buttons[i] ? -1 : 1;
                s_deviceActive[2] = true;
            }
            s_prevMouseButtons[i] = buttons[i];
        }

        const double movementX = static_cast<double>(mouseX - s_lastMouseState.x);
        const double movementY = static_cast<double>(mouseY - s_lastMouseState.y);
        if (mouseX != s_lastMouseState.x || mouseY != s_lastMouseState.y || wheel != 0.0 || hwheel != 0.0 || buttons != s_lastMouseState.buttons) {
            MouseEvent ev;
            ev.x = mouseX;
            ev.y = mouseY;
            ev.movementX = movementX;
            ev.movementY = movementY;
            ev.wheel = wheel;
            ev.hwheel = hwheel;
            ev.buttons = buttons;
            if (s_mouseEvents.size() < 256) {
                s_mouseEvents.push(ev);
            }
            s_lastMouseState = ev;
            s_deviceActive[2] = true;
        }

        s_mouseX = mouseX;
        s_mouseY = mouseY;
        s_mouseMovementX = movementX;
        s_mouseMovementY = movementY;
        s_mouseWheel = wheel;
        s_mouseHWheel = hwheel;
        s_mouseButtons = buttons;

        if (Window::IsInitialized() && !Window::IsMinimized()) {
            Window::Vec2 size = Window::Size();
            const int64_t curWidth = static_cast<int64_t>(size.x);
            const int64_t curHeight = static_cast<int64_t>(size.y);
            if (curWidth > 0 && curHeight > 0) {
                if (s_prevWindowWidth < 0 || s_prevWindowHeight < 0) {
                    s_prevWindowWidth = curWidth;
                    s_prevWindowHeight = curHeight;
                } else if (curWidth == s_suppressResizeWidth && curHeight == s_suppressResizeHeight) {
                    s_prevWindowWidth = curWidth;
                    s_prevWindowHeight = curHeight;
                    s_suppressResizeWidth = -1;
                    s_suppressResizeHeight = -1;
                } else if (curWidth != s_prevWindowWidth || curHeight != s_prevWindowHeight) {
                    s_suppressResizeWidth = -1;
                    s_suppressResizeHeight = -1;
                    s_prevWindowWidth = curWidth;
                    s_prevWindowHeight = curHeight;
                    if (Graphics::GetResizeMode() != 0) {
                        s_resizePending = true;
                        s_resizeWidth = curWidth;
                        s_resizeHeight = curHeight;
                    }
                }
            }
        }

        // Gamepad state and change detection.
        for (std::size_t g = 0; g < MaxGamepads; ++g) {
            const int gamepad = static_cast<int>(g);
            if (!Window::IsGamepadAvailable(gamepad)) {
                continue;
            }

            const int buttonCount = (std::min)(GamepadButtonCount(gamepad), static_cast<int>(MaxGamepadButtons));
            for (int b = 0; b < buttonCount; ++b) {
                s_gamepadPrevButtons[g][b] = s_gamepadButtons[g][b];
                s_gamepadButtons[g][b] = Window::IsGamepadButtonDown(gamepad, b);
                if (s_gamepadButtons[g][b] != s_gamepadPrevButtons[g][b]) {
                    s_gamepadButtonChanges[g][b] = s_gamepadButtons[g][b] ? -1 : 1;
                    const int32_t device = DeviceNumberForGamepad(static_cast<int32_t>(g));
                    if (device > 0 && static_cast<std::size_t>(device) < s_deviceActive.size()) {
                        s_deviceActive[static_cast<std::size_t>(device)] = true;
                    }
                }
            }

            const int axisCount = (std::min)(GamepadAxisCount(gamepad), static_cast<int>(MaxGamepadAxes));
            bool axisChanged = false;
            for (int a = 0; a < axisCount; ++a) {
                s_gamepadPrevAxes[g][a] = s_gamepadAxes[g][a];
                s_gamepadAxes[g][a] = Window::GetGamepadAxisMovement(gamepad, a);
                if (std::abs(s_gamepadAxes[g][a] - s_gamepadPrevAxes[g][a]) > AxisDeadzone) {
                    axisChanged = true;
                }
            }
            if (axisChanged) {
                const int32_t device = DeviceNumberForGamepad(static_cast<int32_t>(g));
                if (device > 0 && static_cast<std::size_t>(device) < s_deviceActive.size()) {
                    s_deviceActive[static_cast<std::size_t>(device)] = true;
                }
            }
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

    double InputState::MouseMovementX() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseMovementX;
    }

    double InputState::MouseMovementY() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_mouseMovementY;
    }

    double InputState::MouseWheel(int32_t axis) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (axis == 1) {
            return s_mouseHWheel;
        }
        return s_mouseWheel;
    }

    int32_t InputState::MouseHidden() {
        if (!Graphics::IsActive()) {
            return 0;
        }
        return Window::IsCursorHidden() ? -1 : 0;
    }

    QBBool InputState::MouseDisabled() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return ToQBBool(s_mouseDisabled);
    }

    void InputState::SetMouseDisabled(bool disabled) {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_mouseDisabled = disabled;
    }

    void InputState::MouseMove(double x, double y) {
        if (!Graphics::IsActive()) {
            return;
        }
        if (MainLoop::IsMainThread()) {
            Window::SetMousePosition(static_cast<int>(x), static_cast<int>(y));
        } else {
            MainLoop::RunOnMainThread([x, y]() { Window::SetMousePosition(static_cast<int>(x), static_cast<int>(y)); });
        }
    }

    QBBool InputState::MouseButton(int32_t button) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (button < 1 || button > 3) {
            return QBFalse;
        }
        return ToQBBool(s_mouseButtons[static_cast<std::size_t>(button - 1)]);
    }

    QBBool InputState::MouseInput() {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (s_mouseEvents.empty()) {
            return QBFalse;
        }
        MouseEvent ev = s_mouseEvents.front();
        s_mouseEvents.pop();
        s_mouseX = ev.x;
        s_mouseY = ev.y;
        s_mouseMovementX = ev.movementX;
        s_mouseMovementY = ev.movementY;
        s_mouseWheel = ev.wheel;
        s_mouseHWheel = ev.hwheel;
        s_mouseButtons = ev.buttons;
        return QBTrue;
    }

    QBBool InputState::Resize() {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (!s_resizePending) {
            return QBFalse;
        }
        s_resizePending = false;
        return QBTrue;
    }

    int64_t InputState::ResizeWidth() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_resizeWidth;
    }

    int64_t InputState::ResizeHeight() {
        std::lock_guard<std::mutex> lock(s_mutex);
        return s_resizeHeight;
    }

    void InputState::ResetResizeBaseline(int64_t width, int64_t height) {
        std::lock_guard<std::mutex> lock(s_mutex);
        s_resizePending = false;
        s_resizeWidth = 0;
        s_resizeHeight = 0;
        if (width <= 0 || height <= 0) {
            s_prevWindowWidth = -1;
            s_prevWindowHeight = -1;
            s_suppressResizeWidth = -1;
            s_suppressResizeHeight = -1;
        } else {
            s_suppressResizeWidth = width;
            s_suppressResizeHeight = height;
        }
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

    QBBool InputState::KeyDown(int32_t key) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (key < 0 || static_cast<std::size_t>(key) >= Window::KeyStateCount) {
            return QBFalse;
        }
        if (s_keys.test(static_cast<std::size_t>(key))) {
            return QBTrue;
        }
        if (key >= 'a' && key <= 'z') {
            return ToQBBool(s_keys.test(static_cast<std::size_t>(key - 32)));
        }
        if (key >= 'A' && key <= 'Z') {
            return ToQBBool(s_keys.test(static_cast<std::size_t>(key + 32)));
        }
        return QBFalse;
    }

    int16_t InputState::Inp(int32_t port) {
        if (port == 0x60) {
            std::lock_guard<std::mutex> lock(s_mutex);
            if (!s_keyHits.empty()) {
                int32_t key = s_keyHits.front();
                return static_cast<int16_t>(key);
            }
            return 0;
        }
        return 0;
    }

    void InputState::KeyClear(int32_t buffer) {
        if (buffer < 0 || buffer > 3) {
            Error::Raise(Error::Code::IllegalFunctionCall);
            return;
        }
        std::lock_guard<std::mutex> lock(s_mutex);
        if (buffer == 0 || buffer == 1) {
            Console::ClearInputBuffer();
            while (!s_charQueue.empty()) {
                s_charQueue.pop();
            }
        }
        if (buffer == 0 || buffer == 2) {
            while (!s_keyHits.empty()) {
                s_keyHits.pop();
            }
        }
        if (buffer == 0 || buffer == 3) {
            Console::ClearInputBuffer();
        }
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

    int32_t InputState::Devices() {
        return TotalDevices();
    }

    DString InputState::DeviceName(int32_t device) {
        if (device < 1 || device > TotalDevices()) {
            return DString("");
        }
        if (device == 1) {
            return DString("[KEYBOARD][BUTTON]");
        }
        if (device == 2) {
            return DString("[MOUSE][BUTTON][AXIS][WHEEL]");
        }
        const int32_t gamepad = GamepadIndexForDevice(device);
        if (gamepad < 0) {
            return DString("");
        }
        const char *name = Window::GetGamepadName(gamepad);
        std::string result = "[CONTROLLER]";
        if (name && name[0] != '\0') {
            result += "[[NAME]";
            result += name;
            result += "]";
        }
        result += "[BUTTON]";
        if (GamepadAxisCount(gamepad) > 0) {
            result += "[AXIS]";
        }
        return DString(result);
    }

    int32_t InputState::LastAxis(int32_t device) {
        if (device < 1 || device > TotalDevices()) {
            return 0;
        }
        if (device == 2) {
            return 2;
        }
        const int32_t gamepad = GamepadIndexForDevice(device);
        if (gamepad < 0) {
            return 0;
        }
        return GamepadAxisCount(gamepad);
    }

    int32_t InputState::LastButton(int32_t device) {
        if (device < 1 || device > TotalDevices()) {
            return 0;
        }
        if (device == 1) {
            return static_cast<int32_t>(Window::KeyboardButtonCount);
        }
        if (device == 2) {
            return static_cast<int32_t>(MouseButtonCount);
        }
        const int32_t gamepad = GamepadIndexForDevice(device);
        if (gamepad < 0) {
            return 0;
        }
        return GamepadButtonCount(gamepad);
    }

    int32_t InputState::LastWheel(int32_t device) {
        if (device < 1 || device > TotalDevices()) {
            return 0;
        }
        if (device == 2) {
            return static_cast<int32_t>(MouseWheelCount);
        }
        return 0;
    }

    int32_t InputState::DeviceInput() {
        std::lock_guard<std::mutex> lock(s_mutex);
        const int32_t total = TotalDevices();
        for (int32_t device = 1; device <= total; ++device) {
            if (static_cast<std::size_t>(device) < s_deviceActive.size() && s_deviceActive[static_cast<std::size_t>(device)]) {
                s_deviceActive[static_cast<std::size_t>(device)] = false;
                s_currentDevice = device;
                return device;
            }
        }
        s_currentDevice = 0;
        return 0;
    }

    QBBool InputState::DeviceInput(int32_t device) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (device < 1 || device > TotalDevices()) {
            return QBFalse;
        }
        s_currentDevice = device;
        if (static_cast<std::size_t>(device) < s_deviceActive.size() && s_deviceActive[static_cast<std::size_t>(device)]) {
            s_deviceActive[static_cast<std::size_t>(device)] = false;
            return QBTrue;
        }
        return QBFalse;
    }

    double InputState::Axis(int32_t axis) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (axis < 1) {
            return 0.0;
        }
        if (s_currentDevice == 2) {
            // Mouse: normalized position relative to the screen center.
            if (axis == 1) {
                return static_cast<double>(NormalizedMouseAxis(s_mouseX, Graphics::GetWidth(-1)));
            }
            if (axis == 2) {
                return static_cast<double>(NormalizedMouseAxis(s_mouseY, Graphics::GetHeight(-1)));
            }
            return 0.0;
        }
        if (s_currentDevice >= 3) {
            const int32_t gamepad = GamepadIndexForDevice(s_currentDevice);
            if (gamepad < 0) {
                return 0.0;
            }
            const int idx = axis - 1;
            if (idx < 0 || idx >= GamepadAxisCount(gamepad)) {
                return 0.0;
            }
            return static_cast<double>(Window::GetGamepadAxisMovement(gamepad, idx));
        }
        return 0.0;
    }

    QBBool InputState::Button(int32_t button) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (button < 1) {
            return QBFalse;
        }
        if (s_currentDevice == 1) {
            if (static_cast<std::size_t>(button) > Window::KeyboardButtonCount) {
                return QBFalse;
            }
            return ToQBBool(s_keyboardButtons.test(static_cast<std::size_t>(button - 1)));
        }
        if (s_currentDevice == 2) {
            if (button < 1 || button > 3) {
                return QBFalse;
            }
            return ToQBBool(s_mouseButtons[static_cast<std::size_t>(button - 1)]);
        }
        if (s_currentDevice >= 3) {
            const int32_t gamepad = GamepadIndexForDevice(s_currentDevice);
            if (gamepad < 0) {
                return QBFalse;
            }
            const int idx = button - 1;
            if (idx < 0 || idx >= GamepadButtonCount(gamepad)) {
                return QBFalse;
            }
            return ToQBBool(Window::IsGamepadButtonDown(gamepad, idx));
        }
        return QBFalse;
    }

    int32_t InputState::ButtonChange(int32_t button) {
        std::lock_guard<std::mutex> lock(s_mutex);
        if (button < 1) {
            return 0;
        }
        if (s_currentDevice == 1) {
            if (static_cast<std::size_t>(button) > s_keyboardButtonChanges.size()) {
                return 0;
            }
            const std::size_t idx = static_cast<std::size_t>(button - 1);
            const int32_t value = s_keyboardButtonChanges[idx];
            s_keyboardButtonChanges[idx] = 0;
            return value;
        }
        if (s_currentDevice == 2) {
            if (button < 1 || button > 3) {
                return 0;
            }
            const std::size_t idx = static_cast<std::size_t>(button - 1);
            const int32_t value = s_mouseButtonChanges[idx];
            s_mouseButtonChanges[idx] = 0;
            return value;
        }
        if (s_currentDevice >= 3) {
            const int32_t gamepad = GamepadIndexForDevice(s_currentDevice);
            if (gamepad < 0) {
                return 0;
            }
            const int idx = button - 1;
            if (idx < 0 || idx >= GamepadButtonCount(gamepad)) {
                return 0;
            }
            const std::size_t gi = static_cast<std::size_t>(gamepad);
            const std::size_t bi = static_cast<std::size_t>(idx);
            const int32_t value = s_gamepadButtonChanges[gi][bi];
            s_gamepadButtonChanges[gi][bi] = 0;
            return value;
        }
        return 0;
    }

    int32_t InputState::Wheel(int32_t wheel) {
        std::lock_guard<std::mutex> lock(s_mutex);
        (void)wheel;
        // _WHEEL depends on _MOUSEMOVEMENTX/Y relative mode, which is not
        // implemented yet; return 0 for now.
        return 0;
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

        double MouseWheel(int32_t axis) {
            return InputState::MouseWheel(axis);
        }

        double MouseMovementX() {
            return InputState::MouseMovementX();
        }

        double MouseMovementY() {
            return InputState::MouseMovementY();
        }

        int32_t MouseHidden() {
            return InputState::MouseHidden();
        }

        QBBool MouseDisabled() {
            return InputState::MouseDisabled();
        }

        void SetMouseDisabled(bool disabled) {
            InputState::SetMouseDisabled(disabled);
        }

        void MouseMove(double x, double y) {
            InputState::MouseMove(x, y);
        }

        int32_t KeyHit() {
            return InputState::KeyHit();
        }

        int16_t Inp(int32_t port) {
            return InputState::Inp(port);
        }

        QBBool KeyDown(int32_t key) {
            return InputState::KeyDown(key);
        }

        void KeyClear(int32_t buffer) {
            InputState::KeyClear(buffer);
        }

        QBBool MouseButton(int32_t button) {
            return InputState::MouseButton(button);
        }

        QBBool MouseInput() {
            return InputState::MouseInput();
        }

        QBBool Resize() {
            return InputState::Resize();
        }

        int64_t ResizeWidth() {
            return InputState::ResizeWidth();
        }

        int64_t ResizeHeight() {
            return InputState::ResizeHeight();
        }

        int32_t Devices() {
            return InputState::Devices();
        }

        DString DeviceName(int32_t device) {
            return InputState::DeviceName(device);
        }

        int32_t LastAxis(int32_t device) {
            return InputState::LastAxis(device);
        }

        int32_t LastButton(int32_t device) {
            return InputState::LastButton(device);
        }

        int32_t LastWheel(int32_t device) {
            return InputState::LastWheel(device);
        }

        int32_t DeviceInput() {
            return InputState::DeviceInput();
        }

        QBBool DeviceInput(int32_t device) {
            return InputState::DeviceInput(device);
        }

        double Axis(int32_t axis) {
            return InputState::Axis(axis);
        }

        QBBool Button(int32_t button) {
            return InputState::Button(button);
        }

        int32_t ButtonChange(int32_t button) {
            return InputState::ButtonChange(button);
        }

        int32_t Wheel(int32_t wheel) {
            return InputState::Wheel(wheel);
        }

        QBBool CapsLock() {
#ifdef _WIN32
            return ToQBBool((::GetKeyState(VK_CAPITAL) & 1) != 0);
#else
            return ToQBBool(Window::GetCapsLockState());
#endif
        }

        void SetCapsLock(int32_t mode) {
#ifdef _WIN32
            const bool on = (::GetKeyState(VK_CAPITAL) & 1) != 0;
            if (mode == 1 && on) {
                return;
            }
            if (mode == 2 && !on) {
                return;
            }
            ::keybd_event(VK_CAPITAL, 0x45, 0, 0);
            ::keybd_event(VK_CAPITAL, 0x45, KEYEVENTF_KEYUP, 0);
#else
            (void)mode;
#endif
        }

        QBBool NumLock() {
#ifdef _WIN32
            return ToQBBool((::GetKeyState(VK_NUMLOCK) & 1) != 0);
#else
            return ToQBBool(Window::GetNumLockState());
#endif
        }

        void SetNumLock(int32_t mode) {
#ifdef _WIN32
            const bool on = (::GetKeyState(VK_NUMLOCK) & 1) != 0;
            if (mode == 1 && on) {
                return;
            }
            if (mode == 2 && !on) {
                return;
            }
            ::keybd_event(VK_NUMLOCK, 0x45, 0, 0);
            ::keybd_event(VK_NUMLOCK, 0x45, KEYEVENTF_KEYUP, 0);
#else
            (void)mode;
#endif
        }

        QBBool ScrollLock() {
#ifdef _WIN32
            return ToQBBool((::GetKeyState(VK_SCROLL) & 1) != 0);
#else
            return ToQBBool(Window::GetScrollLockState());
#endif
        }

        void SetScrollLock(int32_t mode) {
#ifdef _WIN32
            const bool on = (::GetKeyState(VK_SCROLL) & 1) != 0;
            if (mode == 1 && on) {
                return;
            }
            if (mode == 2 && !on) {
                return;
            }
            ::keybd_event(VK_SCROLL, 0x45, 0, 0);
            ::keybd_event(VK_SCROLL, 0x45, KEYEVENTF_KEYUP, 0);
#else
            (void)mode;
#endif
        }

    } // namespace Input

} // namespace QBX
