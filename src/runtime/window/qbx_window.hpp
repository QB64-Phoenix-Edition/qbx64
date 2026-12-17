#include "string/qbx_string.hpp"
#pragma once

#include "graphics/qbx_color.hpp"
#include <bitset>
#include <cstdint>
#include <string>
#include <vector>

namespace QBX {
    namespace Window {

        constexpr std::size_t KeyStateCount = 131072;
        constexpr std::size_t KeyboardButtonCount = 512;

        struct Vec2 {
            float x = 0.0f;
            float y = 0.0f;
        };

        // Window lifecycle.
        bool Initialize(int width, int height, const std::string &title, bool hidden = false, bool resizable = true);
        bool IsInitialized();
        void Shutdown();

        // Close state.
        bool ShouldClose();
        bool IsCloseRequested();
        void SetShouldClose(bool value);

        // Event pump. Must be called on the main thread.
        void PollEvents();

        // Swap front/back buffers.
        void SwapBuffers();

        // Window geometry.
        Vec2 Size();
        Vec2 Position();
        void SetPosition(int x, int y);
        void SetSize(int width, int height);

        // Window state.
        void SetTitle(const std::string &title);
        void Show();
        void Hide();
        void Minimize();
        void ScreenClick(int x, int y, int button);
        void SetResizable(bool resizable);
        bool IsFocused();
        bool IsMinimized();
        Image ScreenImage(int x, int y, int width, int height);
        void ScreenMove(int x, int y);
        void ScreenMoveMiddle();
        void ScreenPrint(const QBX::DString &text);
        void SetFullscreen(int mode, int smooth);
        void SetAllowFullscreen(int mode, int smooth);
        int GetFullscreen();
        int GetFullscreenSmooth();
        void SetIcon(const uint32_t *pixels, int width, int height, const uint32_t *smallPixels = nullptr, int smallWidth = 0, int smallHeight = 0);
        void ResetIcon();
        void SetAcceptFileDrop(bool enabled);
        std::vector<std::string> TakeDroppedFiles();

        // Cursor and mouse lock.
        enum class StandardCursor {
            Arrow,
            PointingHand,
            Text,
            Crosshair,
            ResizeVertical,
            ResizeHorizontal,
            ResizeNWSE,
            ResizeNESW,
            Move,
            Wait,
            Help,
            Cycle,
            NotAllowed,
        };
        void HideCursor();
        void ShowCursor();
        bool IsCursorHidden();
        void SetMouseLock(bool locked);
        bool IsMouseLocked();
        void SetStandardCursor(StandardCursor style);
        void SetCustomCursor(const uint32_t *pixels, int width, int height, int hotspotX, int hotspotY);

        // Window size limits.
        void SetSizeLimits(bool hasMin, int minWidth, int minHeight, bool hasMax, int maxWidth, int maxHeight);

        // Mouse control.
        void SetMousePosition(int x, int y);

        // Monitor info.
        int GetMonitorWidth();
        int GetMonitorHeight();
        int GetMonitorRefreshRate();

        // Native handle (platform dependent: 0=window, 1=display/dc, 2=context, 3=glxWindow).
        void *GetHandle(int type = 0);

        // OpenGL procedure loader for the current context (or nullptr if not available).
        void *GetProcAddress(const char *name);

        // Keyboard input.
        bool IsKeyDown(int key);
        void GetKeysDown(std::bitset<KeyStateCount> &out);
        void GetKeyboardButtonsDown(std::bitset<KeyboardButtonCount> &out);
        bool IsKeyPressed(int key);
        int GetKeyPressed();  // Returns the next key code or 0 when the queue is empty.
        int GetCharPressed(); // Returns the next Unicode char or 0 when the queue is empty.
        bool GetCapsLockState();
        bool GetNumLockState();
        bool GetScrollLockState();

        // Mouse input.
        Vec2 GetMousePosition();
        Vec2 GetMouseDelta();
        float GetMouseWheelMove(int axis = 0);
        bool IsMouseButtonDown(int button);
        bool IsMouseButtonPressed(int button);
        bool IsMouseButtonReleased(int button);

        // Gamepad / controller hardware support.
        void PollGamepads();
        bool IsGamepadAvailable(int gamepad);
        const char *GetGamepadName(int gamepad);
        int GetGamepadButtonCount(int gamepad);
        int GetGamepadAxisCount(int gamepad);
        bool IsGamepadButtonDown(int gamepad, int button);
        float GetGamepadAxisMovement(int gamepad, int axis);
        int GetGamepadButtonPressed();

        // Mouse button constants matching the values used by the input layer.
        constexpr int MouseButtonLeft = 0;
        constexpr int MouseButtonRight = 1;
        constexpr int MouseButtonMiddle = 2;

    } // namespace Window
} // namespace QBX
