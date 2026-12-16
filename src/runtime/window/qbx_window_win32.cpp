// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_window.hpp"
#include "qbx_window_common.hpp"

#if defined(_WIN32)

// Native Win32 window + WGL OpenGL backend.  Mirrors the X11 backend in
// qbx_window_x11.cpp and is compiled only when _WIN32 is defined.

#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif

#    define Rectangle GdiRectangle
#    include <windows.h>
#    undef Rectangle
#    include <windowsx.h>
#    undef IsMinimized
#    undef IsMaximized
#    include <GL/gl.h>
#    include <dwmapi.h>
#    include <mmsystem.h>
#    include <shellapi.h>

#    include <algorithm>
#    include <array>
#    include <deque>
#    include <mutex>
#    include <queue>
#    include <string>
#    include <vector>

#    undef GetProcAddress

namespace QBX {
    namespace Window {

        namespace {

            constexpr std::size_t MouseButtonCount = 3;

            constexpr DWORD kExStyle = WS_EX_APPWINDOW;

            // WGL constants and function pointer types for modern OpenGL context creation.
            [[maybe_unused]] constexpr int WGL_CONTEXT_MAJOR_VERSION_ARB = 0x2091;
            [[maybe_unused]] constexpr int WGL_CONTEXT_MINOR_VERSION_ARB = 0x2092;
            [[maybe_unused]] constexpr int WGL_CONTEXT_LAYER_PLANE_ARB = 0x2093;
            [[maybe_unused]] constexpr int WGL_CONTEXT_FLAGS_ARB = 0x2094;
            [[maybe_unused]] constexpr int WGL_CONTEXT_PROFILE_MASK_ARB = 0x9126;
            [[maybe_unused]] constexpr int WGL_CONTEXT_CORE_PROFILE_BIT_ARB = 0x00000001;
            [[maybe_unused]] constexpr int WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB = 0x00000002;

            [[maybe_unused]] constexpr int WGL_DRAW_TO_WINDOW_ARB = 0x2001;
            [[maybe_unused]] constexpr int WGL_DRAW_TO_BITMAP_ARB = 0x2002;
            [[maybe_unused]] constexpr int WGL_ACCELERATION_ARB = 0x2003;
            [[maybe_unused]] constexpr int WGL_NEED_PALETTE_ARB = 0x2004;
            [[maybe_unused]] constexpr int WGL_NEED_SYSTEM_PALETTE_ARB = 0x2005;
            [[maybe_unused]] constexpr int WGL_SWAP_LAYER_BUFFERS_ARB = 0x2006;
            [[maybe_unused]] constexpr int WGL_SWAP_METHOD_ARB = 0x2007;
            [[maybe_unused]] constexpr int WGL_NUMBER_OVERLAYS_ARB = 0x2008;
            [[maybe_unused]] constexpr int WGL_NUMBER_UNDERLAYS_ARB = 0x2009;
            [[maybe_unused]] constexpr int WGL_TRANSPARENT_ARB = 0x200A;
            [[maybe_unused]] constexpr int WGL_SHARE_DEPTH_ARB = 0x200C;
            [[maybe_unused]] constexpr int WGL_SHARE_STENCIL_ARB = 0x200D;
            [[maybe_unused]] constexpr int WGL_SHARE_ACCUM_ARB = 0x200E;
            [[maybe_unused]] constexpr int WGL_SUPPORT_GDI_ARB = 0x200F;
            [[maybe_unused]] constexpr int WGL_SUPPORT_OPENGL_ARB = 0x2010;
            [[maybe_unused]] constexpr int WGL_DOUBLE_BUFFER_ARB = 0x2011;
            [[maybe_unused]] constexpr int WGL_STEREO_ARB = 0x2012;
            [[maybe_unused]] constexpr int WGL_PIXEL_TYPE_ARB = 0x2013;
            [[maybe_unused]] constexpr int WGL_COLOR_BITS_ARB = 0x2014;
            [[maybe_unused]] constexpr int WGL_RED_BITS_ARB = 0x2015;
            [[maybe_unused]] constexpr int WGL_GREEN_BITS_ARB = 0x2016;
            [[maybe_unused]] constexpr int WGL_BLUE_BITS_ARB = 0x2017;
            [[maybe_unused]] constexpr int WGL_ALPHA_BITS_ARB = 0x201B;
            [[maybe_unused]] constexpr int WGL_DEPTH_BITS_ARB = 0x2022;
            [[maybe_unused]] constexpr int WGL_STENCIL_BITS_ARB = 0x2021;
            [[maybe_unused]] constexpr int WGL_TYPE_RGBA_ARB = 0x202B;
            [[maybe_unused]] constexpr int WGL_TYPE_COLORINDEX_ARB = 0x202C;

            using PFNWGLCHOOSEPIXELFORMATARBPROC = BOOL(WINAPI *)(HDC hdc, const int *piAttribIList, const FLOAT *pfAttribFList, UINT nMaxFormats,
                                                                  int *piFormats, UINT *nNumFormats);
            using PFNWGLCREATECONTEXTATTRIBSARBPROC = HGLRC(WINAPI *)(HDC hdc, HGLRC hShareContext, const int *attribList);

            struct State {
                HWND hwnd = nullptr;
                HDC hdc = nullptr;
                HGLRC hglrc = nullptr;
                HINSTANCE hinstance = nullptr;
                DWORD style = 0;
                int width = 0;
                int height = 0;
                bool shouldClose = false;
                bool focused = false;
                bool minimized = false;
                bool hidden = false;
                bool resizable = true;
                bool cursorHidden = false;
                bool rawKeyboardRegistered = false;

                std::bitset<KeyStateCount> keyDown{};
                std::bitset<KeyStateCount> keyPressedEdges{};
                std::bitset<KeyboardButtonCount> keyboardButtons{};
                std::queue<int> keyPressed;
                std::queue<int> charPressed;

                Vec2 mousePos{};
                float mouseDeltaX = 0.0f;
                float mouseDeltaY = 0.0f;
                int lastClientMouseX = -1;
                int lastClientMouseY = -1;
                bool ignoreNextWarpDelta = false;
                float mouseWheel = 0.0f;
                float mouseHWheel = 0.0f;
                bool mouseLocked = false;
                HCURSOR cursor = nullptr;
                bool ownsCursor = false;
                HICON bigIcon = nullptr;
                HICON smallIcon = nullptr;
                bool isFullscreen = false;
                DWORD savedStyle = 0;
                WINDOWPLACEMENT savedPlacement{};
                bool hasMinLimit = false;
                int minLimitW = 0;
                int minLimitH = 0;
                bool hasMaxLimit = false;
                int maxLimitW = 0;
                int maxLimitH = 0;
                std::array<bool, MouseButtonCount> mouseDown{};
                std::deque<int> mousePressed;
                std::deque<int> mouseReleased;

                struct GamepadSlot {
                    bool available = false;
                    bool isXInput = false;
                    UINT port = 0;
                    std::string name;
                    int axisCount = 0;
                    int buttonCount = 0;
                    std::array<float, 8> axes{};
                    std::array<bool, 32> buttons{};
                    std::array<bool, 32> prevButtons{};
                };

                std::array<GamepadSlot, 4> gamepads{};
                std::queue<int> gamepadButtonPressed;
                uint32_t gamepadProbeCounter = 0;

                std::mutex dropMtx;
                std::vector<std::string> droppedFiles;
            };

            State &S() {
                static State s;
                return s;
            }

            void ApplyCursor(const State &s) {
                SetCursor(s.cursorHidden ? nullptr : (s.cursor != nullptr ? s.cursor : LoadCursorA(nullptr, IDC_ARROW)));
            }

            void UpdateClientCursor(const State &s) {
                POINT point{};
                RECT client{};
                if (s.hwnd != nullptr && GetCursorPos(&point) && WindowFromPoint(point) == s.hwnd && ScreenToClient(s.hwnd, &point) &&
                    GetClientRect(s.hwnd, &client) && PtInRect(&client, point)) {
                    ApplyCursor(s);
                }
            }

            void SelectCursor(State &s, HCURSOR cursor, bool owned) {
                const HCURSOR previous = s.ownsCursor ? s.cursor : nullptr;
                s.cursor = cursor;
                s.ownsCursor = owned;
                UpdateClientCursor(s);
                if (previous != nullptr) {
                    if (GetCursor() == previous) {
                        SetCursor(LoadCursorA(nullptr, IDC_ARROW));
                    }
                    DestroyCursor(previous);
                }
            }

            std::wstring WidenUtf8(const std::string &str) {
                if (str.empty()) {
                    return std::wstring{};
                }
                const int count = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
                if (count <= 0) {
                    return std::wstring{};
                }
                std::wstring wide(static_cast<std::size_t>(count), L'\0');
                MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, wide.data(), count);
                wide.pop_back(); // Remove trailing null from string length.
                return wide;
            }

            DWORD StyleForResizable(bool resizable) {
                if (resizable) {
                    return WS_OVERLAPPEDWINDOW;
                }
                return WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
            }

            void AdjustWindowRectForStyle(int width, int height, DWORD style, RECT &out) {
                out.left = 0;
                out.top = 0;
                out.right = width;
                out.bottom = height;
                AdjustWindowRectEx(&out, style, FALSE, kExStyle);
            }

            int MapKey(int vk) {
                // Printable ASCII range.  Use MapVirtualKeyW to obtain the unshifted
                // character for the current keyboard layout.
                const UINT mapped = MapVirtualKeyW(static_cast<UINT>(vk), MAPVK_VK_TO_CHAR);
                if (mapped != 0 && (mapped & 0x7FFF) >= 32 && (mapped & 0x7FFF) <= 126) {
                    int ch = static_cast<int>(mapped & 0x7F);
                    if (ch >= 'a' && ch <= 'z') {
                        return 'A' + (ch - 'a');
                    }
                    return ch;
                }

                switch (vk) {
                case VK_ESCAPE:
                    return 27;
                case VK_RETURN:
                case VK_EXECUTE:
                    return 13;
                case VK_TAB:
                    return 9;
                case VK_BACK:
                    return 8;
                case VK_INSERT:
                    return 20992;
                case VK_DELETE:
                    return 21248;
                case VK_RIGHT:
                    return 19712;
                case VK_LEFT:
                    return 19200;
                case VK_DOWN:
                    return 20480;
                case VK_UP:
                    return 18432;
                case VK_PRIOR:
                    return 18688;
                case VK_NEXT:
                    return 20736;
                case VK_HOME:
                    return 18176;
                case VK_END:
                    return 20224;
                case VK_CAPITAL:
                    return 280;
                case VK_SCROLL:
                    return 281;
                case VK_NUMLOCK:
                    return 282;
                case VK_SNAPSHOT:
                    return 283;
                case VK_PAUSE:
                    return 284;
                case VK_F1:
                    return 15104;
                case VK_F2:
                    return 15360;
                case VK_F3:
                    return 15616;
                case VK_F4:
                    return 15872;
                case VK_F5:
                    return 16128;
                case VK_F6:
                    return 16384;
                case VK_F7:
                    return 16640;
                case VK_F8:
                    return 16896;
                case VK_F9:
                    return 17152;
                case VK_F10:
                    return 17408;
                case VK_F11:
                    return 34048;
                case VK_F12:
                    return 34304;
                case VK_NUMPAD0:
                    return '0';
                case VK_NUMPAD1:
                    return '1';
                case VK_NUMPAD2:
                    return '2';
                case VK_NUMPAD3:
                    return '3';
                case VK_NUMPAD4:
                    return '4';
                case VK_NUMPAD5:
                    return '5';
                case VK_NUMPAD6:
                    return '6';
                case VK_NUMPAD7:
                    return '7';
                case VK_NUMPAD8:
                    return '8';
                case VK_NUMPAD9:
                    return '9';
                case VK_DECIMAL:
                    return '.';
                case VK_DIVIDE:
                    return '/';
                case VK_MULTIPLY:
                    return '*';
                case VK_SUBTRACT:
                    return '-';
                case VK_ADD:
                    return '+';
                case VK_SEPARATOR:
                    return 335;
                case VK_LSHIFT:
                    return 100304;
                case VK_RSHIFT:
                    return 100303;
                case VK_LCONTROL:
                    return 100306;
                case VK_RCONTROL:
                    return 100305;
                case VK_LMENU:
                    return 100308;
                case VK_RMENU:
                    return 100307;
                case VK_LWIN:
                    return 100310;
                case VK_RWIN:
                    return 100309;
                case VK_SHIFT:
                    return 100304;
                case VK_CONTROL:
                    return 100306;
                case VK_MENU:
                    return 100308;
                case VK_APPS:
                    return 348;
                default:
                    return 0;
                }
            }

            void SetKey(int key, bool down) {
                if (key >= 0 && static_cast<std::size_t>(key) < KeyStateCount) {
                    const std::size_t idx = static_cast<std::size_t>(key);
                    if (down && !S().keyDown.test(idx)) {
                        S().keyPressedEdges.set(idx);
                    }
                    S().keyDown.set(idx, down);
                }
            }

            void ProcessKeyEvent(int vk, bool down) {
                State &s = S();
                const int key = MapKey(vk);
                if (key > 0) {
                    SetKey(key, down);

                    switch (key) {
                    case 27:
                        SetKey(256, down);
                        break;
                    case 13:
                        SetKey(257, down);
                        break;
                    case 9:
                        SetKey(258, down);
                        break;
                    case 8:
                        SetKey(259, down);
                        break;
                    case 19200:
                        SetKey(263, down);
                        break;
                    case 19712:
                        SetKey(262, down);
                        break;
                    case 18432:
                        SetKey(265, down);
                        break;
                    case 20480:
                        SetKey(264, down);
                        break;
                    case 20992:
                        SetKey(260, down);
                        break;
                    case 21248:
                        SetKey(261, down);
                        break;
                    case 18176:
                        SetKey(268, down);
                        break;
                    case 20224:
                        SetKey(269, down);
                        break;
                    case 18688:
                        SetKey(266, down);
                        break;
                    case 20736:
                        SetKey(267, down);
                        break;
                    case 100304:
                        SetKey(340, down);
                        break;
                    case 100303:
                        SetKey(344, down);
                        break;
                    case 100306:
                        SetKey(341, down);
                        break;
                    case 100305:
                        SetKey(345, down);
                        break;
                    case 100308:
                        SetKey(342, down);
                        break;
                    case 100307:
                        SetKey(346, down);
                        break;
                    default:
                        if (key >= 'A' && key <= 'Z') {
                            SetKey(key + 32, down);
                        } else if (key >= 15104 && key <= 17408 && ((key - 15104) % 256) == 0) {
                            int fIndex = (key - 15104) / 256;
                            SetKey(290 + fIndex, down);
                        } else if (key == 34048) {
                            SetKey(300, down);
                        } else if (key == 34304) {
                            SetKey(301, down);
                        }
                        break;
                    }

                    if (down) {
                        s.keyPressed.push(key);
                    }
                }
            }

            void SetKeyboardButton(int button0, bool down) {
                if (button0 >= 0 && static_cast<std::size_t>(button0) < KeyboardButtonCount) {
                    S().keyboardButtons.set(static_cast<std::size_t>(button0), down);
                }
            }

            void ProcessRawKeyboard(const RAWKEYBOARD &kb) {
                if (kb.MakeCode == KEYBOARD_OVERRUN_MAKE_CODE || (kb.Flags & RI_KEY_E1) != 0) {
                    return;
                }

                int scanCode = static_cast<int>(kb.MakeCode & 0xFF);
                if (scanCode == 0 && kb.VKey != 0) {
                    scanCode = static_cast<int>(MapVirtualKeyW(kb.VKey, MAPVK_VK_TO_VSC));
                }
                if (scanCode <= 0 || scanCode > 255) {
                    return;
                }

                const bool isExtended = (kb.Flags & RI_KEY_E0) != 0;
                const bool isDown = (kb.Flags & RI_KEY_BREAK) == 0;
                SetKeyboardButton(scanCode + (isExtended ? 256 : 0), isDown);
            }

            void ProcessRawMouse(const RAWMOUSE &mouse) {
                if ((mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0) {
                    State &s = S();
                    s.mouseDeltaX += static_cast<float>(mouse.lLastX);
                    s.mouseDeltaY += static_cast<float>(mouse.lLastY);
                }
            }

            void ActivateWindow(HWND hwnd) {
                if (hwnd == nullptr) {
                    return;
                }

                ShowWindow(hwnd, IsIconic(hwnd) != FALSE ? SW_RESTORE : SW_SHOW);
                UpdateWindow(hwnd);

                if (GetForegroundWindow() == hwnd) {
                    SetFocus(hwnd);
                    return;
                }

                if (SetForegroundWindow(hwnd) == FALSE || GetForegroundWindow() != hwnd) {
                    HWND fg = GetForegroundWindow();
                    if (fg != nullptr && fg != hwnd) {
                        const DWORD curThread = GetCurrentThreadId();
                        const DWORD fgThread = GetWindowThreadProcessId(fg, nullptr);
                        if (fgThread != 0 && fgThread != curThread && AttachThreadInput(curThread, fgThread, TRUE) != FALSE) {
                            BringWindowToTop(hwnd);
                            SetForegroundWindow(hwnd);
                            SetActiveWindow(hwnd);
                            SetFocus(hwnd);
                            AttachThreadInput(curThread, fgThread, FALSE);
                        }
                    }

                    if (GetForegroundWindow() != hwnd) {
                        SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
                        BringWindowToTop(hwnd);
                        SetForegroundWindow(hwnd);
                        SetActiveWindow(hwnd);
                    }
                }

                SetFocus(hwnd);
            }

            void ResetInput() {
                State &s = S();
                s.keyDown.reset();
                s.keyPressedEdges.reset();
                s.keyboardButtons.reset();
                while (!s.keyPressed.empty()) {
                    s.keyPressed.pop();
                }
                while (!s.charPressed.empty()) {
                    s.charPressed.pop();
                }
                s.mouseDown = {};
                s.mousePressed.clear();
                s.mouseReleased.clear();
                s.mouseDeltaX = 0.0f;
                s.mouseDeltaY = 0.0f;
                s.lastClientMouseX = -1;
                s.lastClientMouseY = -1;
                s.ignoreNextWarpDelta = false;
                s.mouseWheel = 0.0f;
                s.mouseHWheel = 0.0f;
            }

            void ProcessCharEvent(WPARAM wparam) {
                State &s = S();
                const int ch = static_cast<int>(wparam & 0xFFFF);
                if (ch != 0) {
                    s.charPressed.push(ch);
                }
            }

            void ProcessMouseButton(int button, bool down, LPARAM lParam) {
                State &s = S();
                if (button < 0 || static_cast<std::size_t>(button) >= MouseButtonCount) {
                    return;
                }
                s.mousePos.x = static_cast<float>(GET_X_LPARAM(lParam));
                s.mousePos.y = static_cast<float>(GET_Y_LPARAM(lParam));
                s.mouseDown[static_cast<std::size_t>(button)] = down;
                if (down) {
                    s.mousePressed.push_back(button);
                } else {
                    s.mouseReleased.push_back(button);
                }
            }

            void UpdateClientSize() {
                State &s = S();
                if (s.hwnd == nullptr) {
                    return;
                }
                RECT rect{};
                if (GetClientRect(s.hwnd, &rect) != 0) {
                    s.width = rect.right - rect.left;
                    s.height = rect.bottom - rect.top;
                }
            }

            bool CreateGlContext(HDC hdc, HGLRC &outContext) {
                // Load WGL extension pointers through a temporary dummy context, then
                // create a 3.3 core profile context if possible and fall back to a
                // legacy context if necessary.  The pixel format is set only once.
                HINSTANCE hinstance = GetModuleHandleW(nullptr);

                WNDCLASSW dummyClass{};
                dummyClass.lpfnWndProc = DefWindowProcW;
                dummyClass.hInstance = hinstance;
                dummyClass.lpszClassName = L"QBX64Dummy";
                if (RegisterClassW(&dummyClass) == 0) {
                    return false;
                }

                HWND dummyHwnd = CreateWindowExW(0, L"QBX64Dummy", L"QBX64Dummy", WS_OVERLAPPED, 0, 0, 1, 1, nullptr, nullptr, hinstance, nullptr);
                if (dummyHwnd == nullptr) {
                    UnregisterClassW(L"QBX64Dummy", hinstance);
                    return false;
                }

                HDC dummyDC = GetDC(dummyHwnd);
                PIXELFORMATDESCRIPTOR pfd{};
                pfd.nSize = sizeof(pfd);
                pfd.nVersion = 1;
                pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
                pfd.iPixelType = PFD_TYPE_RGBA;
                pfd.cColorBits = 24;
                pfd.cAlphaBits = 8;
                pfd.cDepthBits = 24;
                pfd.cStencilBits = 8;
                pfd.iLayerType = PFD_MAIN_PLANE;

                int dummyFormat = ChoosePixelFormat(dummyDC, &pfd);
                if (dummyFormat == 0 || SetPixelFormat(dummyDC, dummyFormat, &pfd) == FALSE) {
                    ReleaseDC(dummyHwnd, dummyDC);
                    DestroyWindow(dummyHwnd);
                    UnregisterClassW(L"QBX64Dummy", hinstance);
                    return false;
                }

                HGLRC dummyContext = wglCreateContext(dummyDC);
                if (dummyContext == nullptr || wglMakeCurrent(dummyDC, dummyContext) == FALSE) {
                    if (dummyContext != nullptr) {
                        wglDeleteContext(dummyContext);
                    }
                    ReleaseDC(dummyHwnd, dummyDC);
                    DestroyWindow(dummyHwnd);
                    UnregisterClassW(L"QBX64Dummy", hinstance);
                    return false;
                }

                auto *choosePixelFormat = reinterpret_cast<PFNWGLCHOOSEPIXELFORMATARBPROC>(wglGetProcAddress("wglChoosePixelFormatARB"));
                auto *createContextAttribs = reinterpret_cast<PFNWGLCREATECONTEXTATTRIBSARBPROC>(wglGetProcAddress("wglCreateContextAttribsARB"));

                wglMakeCurrent(nullptr, nullptr);
                wglDeleteContext(dummyContext);
                ReleaseDC(dummyHwnd, dummyDC);
                DestroyWindow(dummyHwnd);
                UnregisterClassW(L"QBX64Dummy", hinstance);

                bool pixelFormatSet = false;

                if (choosePixelFormat != nullptr && createContextAttribs != nullptr) {
                    int attribs[] = {WGL_DRAW_TO_WINDOW_ARB,
                                     1,
                                     WGL_SUPPORT_OPENGL_ARB,
                                     1,
                                     WGL_DOUBLE_BUFFER_ARB,
                                     1,
                                     WGL_PIXEL_TYPE_ARB,
                                     WGL_TYPE_RGBA_ARB,
                                     WGL_COLOR_BITS_ARB,
                                     24,
                                     WGL_ALPHA_BITS_ARB,
                                     8,
                                     WGL_DEPTH_BITS_ARB,
                                     24,
                                     WGL_STENCIL_BITS_ARB,
                                     8,
                                     0};

                    int pixelFormat = 0;
                    UINT numFormats = 0;
                    if (choosePixelFormat(hdc, attribs, nullptr, 1, &pixelFormat, &numFormats) != FALSE && numFormats > 0) {
                        PIXELFORMATDESCRIPTOR chosenPfd{};
                        DescribePixelFormat(hdc, pixelFormat, sizeof(chosenPfd), &chosenPfd);
                        if (SetPixelFormat(hdc, pixelFormat, &chosenPfd) != FALSE) {
                            pixelFormatSet = true;
                            // Request a 2.1 compatibility profile so the fixed-function
                            // immediate-mode renderer is available.
                            int contextAttribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB,
                                                    2,
                                                    WGL_CONTEXT_MINOR_VERSION_ARB,
                                                    1,
                                                    WGL_CONTEXT_PROFILE_MASK_ARB,
                                                    WGL_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
                                                    0};

                            HGLRC context = createContextAttribs(hdc, nullptr, contextAttribs);
                            if (context != nullptr) {
                                outContext = context;
                                return true;
                            }
                            // Fall through and try a legacy context with the pixel format already set.
                        }
                    }
                }

                if (!pixelFormatSet) {
                    int format = ChoosePixelFormat(hdc, &pfd);
                    if (format == 0 || SetPixelFormat(hdc, format, &pfd) == FALSE) {
                        return false;
                    }
                }

                HGLRC context = wglCreateContext(hdc);
                if (context == nullptr) {
                    return false;
                }

                outContext = context;
                return true;
            }

            LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
                State &s = S();

                switch (msg) {
                case WM_ACTIVATE:
                    if (LOWORD(wParam) != WA_INACTIVE) {
                        s.focused = true;
                    } else {
                        s.focused = false;
                    }
                    break;
                case WM_SETFOCUS:
                    s.focused = true;
                    if (s.mouseLocked && s.hwnd != nullptr) {
                        RECT rect;
                        if (GetClientRect(s.hwnd, &rect)) {
                            POINT ul{rect.left, rect.top};
                            POINT lr{rect.right, rect.bottom};
                            ClientToScreen(s.hwnd, &ul);
                            ClientToScreen(s.hwnd, &lr);
                            RECT clipRect{ul.x, ul.y, lr.x, lr.y};
                            ClipCursor(&clipRect);
                        }
                    }
                    break;
                case WM_KILLFOCUS:
                    s.focused = false;
                    s.keyDown.reset();
                    s.keyboardButtons.reset();
                    if (s.mouseLocked) {
                        ClipCursor(nullptr);
                    }
                    break;
                case WM_INPUT: {
                    if (GET_RAWINPUT_CODE_WPARAM(wParam) == RIM_INPUT) {
                        UINT size = 0;
                        HRAWINPUT rawHandle = reinterpret_cast<HRAWINPUT>(lParam);
                        if (GetRawInputData(rawHandle, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER)) == 0 && size > 0) {
                            std::array<BYTE, sizeof(RAWINPUT) + 64> stackBuffer{};
                            std::vector<BYTE> heapBuffer;
                            BYTE *dataPtr = stackBuffer.data();
                            if (size > stackBuffer.size()) {
                                heapBuffer.resize(size);
                                dataPtr = heapBuffer.data();
                            }
                            if (GetRawInputData(rawHandle, RID_INPUT, dataPtr, &size, sizeof(RAWINPUTHEADER)) == size) {
                                const RAWINPUT *raw = reinterpret_cast<const RAWINPUT *>(dataPtr);
                                if (raw->header.dwType == RIM_TYPEKEYBOARD) {
                                    ProcessRawKeyboard(raw->data.keyboard);
                                } else if (raw->header.dwType == RIM_TYPEMOUSE) {
                                    ProcessRawMouse(raw->data.mouse);
                                }
                            }
                        }
                    }
                    break;
                }
                case WM_SIZE:
                    if (wParam == SIZE_MINIMIZED) {
                        s.minimized = true;
                        s.hidden = false;
                    } else if (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED) {
                        s.minimized = false;
                        s.hidden = false;
                    }
                    UpdateClientSize();
                    break;
                case WM_MOVE:
                    // Position is queried on demand; no state update required.
                    break;
                case WM_CLOSE:
                    s.shouldClose = true;
                    return 0;
                case WM_DROPFILES: {
                    HDROP hDrop = reinterpret_cast<HDROP>(wParam);
                    if (hDrop != nullptr) {
                        const UINT count = DragQueryFileW(hDrop, 0xFFFFFFFFu, nullptr, 0);
                        std::vector<std::string> paths;
                        paths.reserve(count);
                        for (UINT i = 0; i < count; ++i) {
                            const UINT len = DragQueryFileW(hDrop, i, nullptr, 0);
                            if (len > 0) {
                                std::wstring wbuf(static_cast<std::size_t>(len), L'\0');
                                DragQueryFileW(hDrop, i, wbuf.data(), len + 1);
                                int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), static_cast<int>(len), nullptr, 0, nullptr, nullptr);
                                if (utf8Len > 0) {
                                    std::string utf8(static_cast<std::size_t>(utf8Len), '\0');
                                    WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), static_cast<int>(len), utf8.data(), utf8Len, nullptr, nullptr);
                                    paths.push_back(std::move(utf8));
                                }
                            }
                        }
                        DragFinish(hDrop);
                        if (!paths.empty()) {
                            std::lock_guard<std::mutex> dlock(s.dropMtx);
                            for (auto &p : paths) {
                                s.droppedFiles.push_back(std::move(p));
                            }
                        }
                    }
                    return 0;
                }
                case WM_SYSCOMMAND:
                    if ((wParam & 0xFFF0) == SC_KEYMENU) {
                        return 0;
                    }
                    break;
                case WM_KEYDOWN:
                case WM_SYSKEYDOWN: {
                    const int scanCode = static_cast<int>((lParam >> 16) & 0xFF);
                    const bool isExtended = (lParam & 0x01000000) != 0;
                    if (scanCode > 0 && scanCode <= 255) {
                        SetKeyboardButton(scanCode + (isExtended ? 256 : 0), true);
                    }
                    int vk = static_cast<int>(wParam);
                    if (vk == VK_SHIFT) {
                        int vsc = (lParam & 0x00FF0000) >> 16;
                        int resolvedVk = MapVirtualKeyW(vsc, MAPVK_VSC_TO_VK_EX);
                        if (resolvedVk == VK_LSHIFT || resolvedVk == VK_RSHIFT) {
                            vk = resolvedVk;
                        }
                    } else if (vk == VK_CONTROL) {
                        vk = isExtended ? VK_RCONTROL : VK_LCONTROL;
                    } else if (vk == VK_MENU) {
                        vk = isExtended ? VK_RMENU : VK_LMENU;
                    }
                    if (msg == WM_SYSKEYDOWN && vk == VK_RETURN && (lParam & 0x20000000) != 0 && (lParam & 0x40000000) == 0) {
                        if (Internal::TryCycleFullscreen()) {
                            return 0;
                        }
                    }
                    ProcessKeyEvent(vk, true);
                    if (msg == WM_SYSKEYDOWN && vk == VK_F4 && (lParam & 0x20000000) != 0) {
                        break;
                    }
                    return 0;
                }
                case WM_KEYUP:
                case WM_SYSKEYUP: {
                    const int scanCode = static_cast<int>((lParam >> 16) & 0xFF);
                    const bool isExtended = (lParam & 0x01000000) != 0;
                    if (scanCode > 0 && scanCode <= 255) {
                        SetKeyboardButton(scanCode + (isExtended ? 256 : 0), false);
                    }
                    int vk = static_cast<int>(wParam);
                    if (vk == VK_SHIFT) {
                        int vsc = (lParam & 0x00FF0000) >> 16;
                        int resolvedVk = MapVirtualKeyW(vsc, MAPVK_VSC_TO_VK_EX);
                        if (resolvedVk == VK_LSHIFT || resolvedVk == VK_RSHIFT) {
                            vk = resolvedVk;
                        }
                    } else if (vk == VK_CONTROL) {
                        vk = isExtended ? VK_RCONTROL : VK_LCONTROL;
                    } else if (vk == VK_MENU) {
                        vk = isExtended ? VK_RMENU : VK_LMENU;
                    }
                    ProcessKeyEvent(vk, false);
                    return 0;
                }
                case WM_CHAR:
                    ProcessCharEvent(wParam);
                    return 0;
                case WM_SYSCHAR:
                    ProcessCharEvent(wParam);
                    return 0;
                case WM_LBUTTONDOWN:
                    ProcessMouseButton(0, true, lParam);
                    break;
                case WM_LBUTTONUP:
                    ProcessMouseButton(0, false, lParam);
                    break;
                case WM_RBUTTONDOWN:
                    ProcessMouseButton(1, true, lParam);
                    break;
                case WM_RBUTTONUP:
                    ProcessMouseButton(1, false, lParam);
                    break;
                case WM_MBUTTONDOWN:
                    ProcessMouseButton(2, true, lParam);
                    break;
                case WM_MBUTTONUP:
                    ProcessMouseButton(2, false, lParam);
                    break;
                case WM_MOUSEMOVE: {
                    const int curX = GET_X_LPARAM(lParam);
                    const int curY = GET_Y_LPARAM(lParam);
                    s.mousePos.x = static_cast<float>(curX);
                    s.mousePos.y = static_cast<float>(curY);
                    if (s.ignoreNextWarpDelta) {
                        s.ignoreNextWarpDelta = false;
                        s.lastClientMouseX = curX;
                        s.lastClientMouseY = curY;
                        break;
                    }
                    if (!s.rawKeyboardRegistered && s.lastClientMouseX >= 0 && s.lastClientMouseY >= 0) {
                        s.mouseDeltaX += static_cast<float>(curX - s.lastClientMouseX);
                        s.mouseDeltaY += static_cast<float>(curY - s.lastClientMouseY);
                    }
                    s.lastClientMouseX = curX;
                    s.lastClientMouseY = curY;
                    if (s.mouseLocked && s.focused && s.hwnd != nullptr) {
                        RECT rect{};
                        if (GetClientRect(s.hwnd, &rect) != 0) {
                            const int cx = (rect.right - rect.left) / 2;
                            const int cy = (rect.bottom - rect.top) / 2;
                            if (curX != cx || curY != cy) {
                                POINT pt{cx, cy};
                                ClientToScreen(s.hwnd, &pt);
                                s.ignoreNextWarpDelta = true;
                                SetCursorPos(pt.x, pt.y);
                            }
                        }
                    }
                    break;
                }
                case WM_MOUSEWHEEL: {
                    POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                    ScreenToClient(hwnd, &pt);
                    s.mousePos.x = static_cast<float>(pt.x);
                    s.mousePos.y = static_cast<float>(pt.y);
                    s.mouseWheel += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                    break;
                }
                case WM_MOUSEHWHEEL: {
                    POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
                    ScreenToClient(hwnd, &pt);
                    s.mousePos.x = static_cast<float>(pt.x);
                    s.mousePos.y = static_cast<float>(pt.y);
                    s.mouseHWheel += static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
                    break;
                }
                case WM_GETMINMAXINFO: {
                    if (s.isFullscreen) {
                        break;
                    }
                    LPMINMAXINFO mmi = reinterpret_cast<LPMINMAXINFO>(lParam);
                    if (!s.resizable) {
                        RECT r{};
                        AdjustWindowRectForStyle(s.width, s.height, s.style, r);
                        const int windowWidth = r.right - r.left;
                        const int windowHeight = r.bottom - r.top;
                        mmi->ptMinTrackSize.x = windowWidth;
                        mmi->ptMinTrackSize.y = windowHeight;
                        mmi->ptMaxTrackSize.x = windowWidth;
                        mmi->ptMaxTrackSize.y = windowHeight;
                    } else {
                        if (s.hasMinLimit) {
                            RECT r{};
                            AdjustWindowRectForStyle(s.minLimitW, s.minLimitH, s.style, r);
                            mmi->ptMinTrackSize.x = r.right - r.left;
                            mmi->ptMinTrackSize.y = r.bottom - r.top;
                        }
                        if (s.hasMaxLimit) {
                            RECT r{};
                            AdjustWindowRectForStyle(s.maxLimitW, s.maxLimitH, s.style, r);
                            mmi->ptMaxTrackSize.x = r.right - r.left;
                            mmi->ptMaxTrackSize.y = r.bottom - r.top;
                        }
                    }
                    return 0;
                }
                case WM_SETCURSOR: {
                    if (LOWORD(lParam) == HTCLIENT) {
                        ApplyCursor(s);
                        return TRUE;
                    }
                    break;
                }
                case WM_ERASEBKGND:
                    return 1;
                case WM_PAINT:
                    ValidateRect(hwnd, nullptr);
                    return 0;
                default:
                    break;
                }

                return DefWindowProcW(hwnd, msg, wParam, lParam);
            }

        } // namespace

        bool Initialize(int width, int height, const std::string &title, bool hidden, bool resizable) {
            State &s = S();
            if (s.hwnd != nullptr) {
                return true;
            }

            s.hinstance = GetModuleHandleW(nullptr);
            if (s.hinstance == nullptr) {
                return false;
            }

            WNDCLASSW wc{};
            wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
            wc.lpfnWndProc = WndProc;
            wc.hInstance = s.hinstance;
            wc.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
            wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
            wc.hbrBackground = nullptr;
            wc.lpszClassName = L"QBX64Window";

            if (RegisterClassW(&wc) == 0) {
                return false;
            }

            s.resizable = resizable;
            s.style = StyleForResizable(resizable);

            RECT windowRect{};
            AdjustWindowRectForStyle(width, height, s.style, windowRect);
            const int windowWidth = windowRect.right - windowRect.left;
            const int windowHeight = windowRect.bottom - windowRect.top;

            const std::wstring wideTitle = WidenUtf8(title);

            s.hwnd =
                CreateWindowExW(kExStyle, L"QBX64Window", wideTitle.c_str(), s.style, 0, 0, windowWidth, windowHeight, nullptr, nullptr, s.hinstance, nullptr);

            if (s.hwnd == nullptr) {
                UnregisterClassW(L"QBX64Window", s.hinstance);
                return false;
            }

            s.hdc = GetDC(s.hwnd);
            if (s.hdc == nullptr) {
                DestroyWindow(s.hwnd);
                UnregisterClassW(L"QBX64Window", s.hinstance);
                s.hwnd = nullptr;
                return false;
            }

            s.width = width;
            s.height = height;
            s.hidden = hidden;
            s.minimized = false;
            s.shouldClose = false;

            if (!CreateGlContext(s.hdc, s.hglrc)) {
                ReleaseDC(s.hwnd, s.hdc);
                DestroyWindow(s.hwnd);
                UnregisterClassW(L"QBX64Window", s.hinstance);
                s.hwnd = nullptr;
                s.hdc = nullptr;
                return false;
            }

            if (wglMakeCurrent(s.hdc, s.hglrc) == FALSE) {
                wglDeleteContext(s.hglrc);
                ReleaseDC(s.hwnd, s.hdc);
                DestroyWindow(s.hwnd);
                UnregisterClassW(L"QBX64Window", s.hinstance);
                s.hwnd = nullptr;
                s.hdc = nullptr;
                s.hglrc = nullptr;
                return false;
            }

            RAWINPUTDEVICE rids[2]{};
            rids[0].usUsagePage = 0x01; // HID_USAGE_PAGE_GENERIC
            rids[0].usUsage = 0x06;     // HID_USAGE_GENERIC_KEYBOARD
            rids[0].dwFlags = 0;
            rids[0].hwndTarget = s.hwnd;
            rids[1].usUsagePage = 0x01; // HID_USAGE_PAGE_GENERIC
            rids[1].usUsage = 0x02;     // HID_USAGE_GENERIC_MOUSE
            rids[1].dwFlags = 0;
            rids[1].hwndTarget = s.hwnd;
            s.rawKeyboardRegistered = (RegisterRawInputDevices(rids, 2, sizeof(rids[0])) != FALSE);

            if (!hidden) {
                ActivateWindow(s.hwnd);
            }

            PollEvents();
            ResetInput();
            return true;
        }

        bool IsInitialized() {
            return S().hwnd != nullptr;
        }

        void Shutdown() {
            State &s = S();
            if (s.hwnd == nullptr) {
                return;
            }
            SetMouseLock(false);

            if (s.rawKeyboardRegistered) {
                RAWINPUTDEVICE rid{};
                rid.usUsagePage = 0x01;
                rid.usUsage = 0x06;
                rid.dwFlags = RIDEV_REMOVE;
                rid.hwndTarget = nullptr;
                RegisterRawInputDevices(&rid, 1, sizeof(rid));
                s.rawKeyboardRegistered = false;
            }

            wglMakeCurrent(nullptr, nullptr);
            if (s.hglrc != nullptr) {
                wglDeleteContext(s.hglrc);
                s.hglrc = nullptr;
            }
            if (s.hdc != nullptr) {
                ReleaseDC(s.hwnd, s.hdc);
                s.hdc = nullptr;
            }
            if (s.hwnd != nullptr) {
                DestroyWindow(s.hwnd);
                s.hwnd = nullptr;
            }
            if (s.hinstance != nullptr) {
                UnregisterClassW(L"QBX64Window", s.hinstance);
            }

            if (s.bigIcon != nullptr) {
                DestroyIcon(s.bigIcon);
                s.bigIcon = nullptr;
            }
            if (s.smallIcon != nullptr) {
                DestroyIcon(s.smallIcon);
                s.smallIcon = nullptr;
            }
            s.isFullscreen = false;
            s.style = 0;
            s.shouldClose = false;
            s.focused = false;
            s.minimized = false;
            s.hidden = false;
            s.cursorHidden = false;
            SelectCursor(s, nullptr, false);
            ResetInput();
        }

        bool IsCloseRequested() {
            return S().shouldClose;
        }

        bool ShouldClose() {
            return IsCloseRequested();
        }

        void SetShouldClose(bool value) {
            S().shouldClose = value;
        }

        void PollEvents() {
            State &s = S();
            if (s.hwnd != nullptr) {
                MSG msg{};
                while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE) != 0) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
            }
            PollGamepads();
        }

        void SwapBuffers() {
            State &s = S();
            if (s.hdc != nullptr) {
                ::SwapBuffers(s.hdc);
            }
        }

        Vec2 Size() {
            State &s = S();
            if (s.hwnd == nullptr) {
                return {};
            }
            RECT rect{};
            if (GetClientRect(s.hwnd, &rect) != 0) {
                return {static_cast<float>(rect.right - rect.left), static_cast<float>(rect.bottom - rect.top)};
            }
            return {static_cast<float>(s.width), static_cast<float>(s.height)};
        }

        Vec2 Position() {
            State &s = S();
            if (s.hwnd == nullptr) {
                return {};
            }
            RECT rect{};
            if (GetWindowRect(s.hwnd, &rect) != 0) {
                return {static_cast<float>(rect.left), static_cast<float>(rect.top)};
            }
            return {};
        }

        void SetPosition(int x, int y) {
            State &s = S();
            if (s.hwnd != nullptr) {
                SetWindowPos(s.hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
        }

        void SetSize(int width, int height) {
            State &s = S();
            if (s.hwnd == nullptr || width <= 0 || height <= 0) {
                return;
            }
            s.width = width;
            s.height = height;
            RECT rect{};
            AdjustWindowRectForStyle(width, height, s.style, rect);
            const int windowWidth = rect.right - rect.left;
            const int windowHeight = rect.bottom - rect.top;
            SetWindowPos(s.hwnd, nullptr, 0, 0, windowWidth, windowHeight, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }

        void SetTitle(const std::string &title) {
            State &s = S();
            if (s.hwnd != nullptr) {
                const std::wstring wideTitle = WidenUtf8(title);
                SetWindowTextW(s.hwnd, wideTitle.c_str());
            }
        }

        void Show() {
            State &s = S();
            if (s.hwnd != nullptr) {
                ActivateWindow(s.hwnd);
                s.hidden = false;
                if (s.minimized) {
                    s.minimized = false;
                }
            }
        }

        void Hide() {
            State &s = S();
            if (s.hwnd != nullptr) {
                ShowWindow(s.hwnd, SW_HIDE);
                s.hidden = true;
                s.minimized = false;
            }
        }

        void SetResizable(bool resizable) {
            State &s = S();
            if (s.hwnd == nullptr) {
                s.resizable = resizable;
                return;
            }
            UpdateClientSize();
            s.resizable = resizable;
            s.style = StyleForResizable(resizable);
            SetWindowLongPtrW(s.hwnd, GWL_STYLE, static_cast<LONG_PTR>(s.style));
            SetWindowPos(s.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }

        bool IsFocused() {
            return S().focused;
        }

        bool IsMinimized() {
            State &s = S();
            if (s.hwnd == nullptr) {
                return false;
            }
            return IsIconic(s.hwnd) != 0 || s.minimized;
        }

        void Minimize() {
            State &s = S();
            if (s.hwnd != nullptr) {
                ShowWindow(s.hwnd, SW_MINIMIZE);
            }
        }

        void ScreenClick(int x, int y, int button) {
            SetCursorPos(x, y);
            INPUT input = {};
            input.type = INPUT_MOUSE;
            if (button == 1) {
                input.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
                SendInput(1, &input, sizeof(INPUT));
                input.mi.dwFlags = MOUSEEVENTF_LEFTUP;
                SendInput(1, &input, sizeof(INPUT));
            } else if (button == 2) {
                input.mi.dwFlags = MOUSEEVENTF_RIGHTDOWN;
                SendInput(1, &input, sizeof(INPUT));
                input.mi.dwFlags = MOUSEEVENTF_RIGHTUP;
                SendInput(1, &input, sizeof(INPUT));
            } else if (button == 3) {
                input.mi.dwFlags = MOUSEEVENTF_MIDDLEDOWN;
                SendInput(1, &input, sizeof(INPUT));
                input.mi.dwFlags = MOUSEEVENTF_MIDDLEUP;
                SendInput(1, &input, sizeof(INPUT));
            }
        }

        void ScreenMove(int x, int y) {
            State &s = S();
            if (s.hwnd == nullptr)
                return;
            SetWindowPos(s.hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        }

        void ScreenMoveMiddle() {
            State &s = S();
            if (s.hwnd == nullptr)
                return;
            RECT rect;
            if (GetWindowRect(s.hwnd, &rect)) {
                int w = rect.right - rect.left;
                int h = rect.bottom - rect.top;

                HMONITOR hMonitor = MonitorFromWindow(s.hwnd, MONITOR_DEFAULTTOPRIMARY);
                MONITORINFO mi;
                mi.cbSize = sizeof(mi);
                if (GetMonitorInfoA(hMonitor, &mi)) {
                    int monW = mi.rcMonitor.right - mi.rcMonitor.left;
                    int monH = mi.rcMonitor.bottom - mi.rcMonitor.top;
                    int x = mi.rcMonitor.left + (monW - w) / 2;
                    int y = mi.rcMonitor.top + (monH - h) / 2;
                    SetWindowPos(s.hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                } else {
                    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
                    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
                    SetWindowPos(s.hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
                }
            }
        }

        void ScreenPrint(const QBX::DString &text) {
            INPUT input;
            int64_t i = 0;
            while (i < text.Length()) {
                uint8_t c = text.Data()[i];
                if (c == 9) {
                    ZeroMemory(&input, sizeof(INPUT));
                    input.ki.wVk = VK_TAB;
                    input.type = INPUT_KEYBOARD;
                    SendInput(1, &input, sizeof(INPUT));
                    input.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &input, sizeof(INPUT));
                    i++;
                    continue;
                }
                if (c == 8) {
                    ZeroMemory(&input, sizeof(INPUT));
                    input.ki.wVk = VK_BACK;
                    input.type = INPUT_KEYBOARD;
                    SendInput(1, &input, sizeof(INPUT));
                    input.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &input, sizeof(INPUT));
                    i++;
                    continue;
                }
                if (c == 13) {
                    ZeroMemory(&input, sizeof(INPUT));
                    input.ki.wVk = VK_RETURN;
                    input.type = INPUT_KEYBOARD;
                    SendInput(1, &input, sizeof(INPUT));
                    input.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &input, sizeof(INPUT));
                    i++;
                    continue;
                }

                if ((c >= 1) && (c <= 26)) {
                    ZeroMemory(&input, sizeof(INPUT));
                    input.type = INPUT_KEYBOARD;
                    input.ki.wVk = VK_CONTROL;
                    SendInput(1, &input, sizeof(INPUT));
                    ZeroMemory(&input, sizeof(INPUT));
                    input.ki.wVk = VkKeyScanA(64 + c) & 255;
                    input.type = INPUT_KEYBOARD;
                    SendInput(1, &input, sizeof(INPUT));
                    input.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &input, sizeof(INPUT));
                    ZeroMemory(&input, sizeof(INPUT));
                    input.type = INPUT_KEYBOARD;
                    input.ki.wVk = VK_CONTROL;
                    input.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &input, sizeof(INPUT));
                    i++;
                    continue;
                }

                if (c == 0) {
                    if (i == text.Length() - 1) {
                        i++;
                        continue;
                    }
                    i++;
                    c = text.Data()[i];
                    if (c == 15) { // SHIFT+TAB
                        ZeroMemory(&input, sizeof(INPUT));
                        input.type = INPUT_KEYBOARD;
                        input.ki.wVk = VK_SHIFT;
                        SendInput(1, &input, sizeof(INPUT));
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_TAB;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                        ZeroMemory(&input, sizeof(INPUT));
                        input.type = INPUT_KEYBOARD;
                        input.ki.wVk = VK_SHIFT;
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 75) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_LEFT;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 77) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_RIGHT;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 72) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_UP;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 80) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_DOWN;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 82) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_INSERT;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 71) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_HOME;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 83) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_DELETE;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 79) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_END;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 81) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_NEXT;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    } else if (c == 73) {
                        ZeroMemory(&input, sizeof(INPUT));
                        input.ki.wVk = VK_PRIOR;
                        input.type = INPUT_KEYBOARD;
                        SendInput(1, &input, sizeof(INPUT));
                        input.ki.dwFlags = KEYEVENTF_KEYUP;
                        SendInput(1, &input, sizeof(INPUT));
                    }
                    i++;
                    continue;
                }

                if ((c > 126) || (c < 32)) {
                    i++;
                    continue;
                }

                SHORT x = VkKeyScanA((char)c);
                int vk = x & 255;
                int s = (x >> 8) & 255;

                if (s & 1) {
                    ZeroMemory(&input, sizeof(INPUT));
                    input.type = INPUT_KEYBOARD;
                    input.ki.wVk = VK_SHIFT;
                    SendInput(1, &input, sizeof(INPUT));
                }

                ZeroMemory(&input, sizeof(INPUT));
                input.type = INPUT_KEYBOARD;
                input.ki.wVk = vk;
                SendInput(1, &input, sizeof(INPUT));

                ZeroMemory(&input, sizeof(INPUT));
                input.type = INPUT_KEYBOARD;
                input.ki.wVk = vk;
                input.ki.dwFlags = KEYEVENTF_KEYUP;
                SendInput(1, &input, sizeof(INPUT));

                if (s & 1) {
                    ZeroMemory(&input, sizeof(INPUT));
                    input.type = INPUT_KEYBOARD;
                    input.ki.wVk = VK_SHIFT;
                    input.ki.dwFlags = KEYEVENTF_KEYUP;
                    SendInput(1, &input, sizeof(INPUT));
                }

                i++;
            }
        }

        Image ScreenImage(int x, int y, int width, int height) {
            if (width <= 0 || height <= 0) {
                return Image{};
            }
            HDC hScreenDC = GetDC(nullptr);
            if (!hScreenDC)
                return Image{};
            HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
            if (!hMemoryDC) {
                ReleaseDC(nullptr, hScreenDC);
                return Image{};
            }

            BITMAPINFO bmi = {};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = width;
            bmi.bmiHeader.biHeight = -height; // Top-down
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;

            void *pixels = nullptr;
            HBITMAP hBitmap = CreateDIBSection(hScreenDC, &bmi, DIB_RGB_COLORS, &pixels, nullptr, 0);
            if (!hBitmap) {
                DeleteDC(hMemoryDC);
                ReleaseDC(nullptr, hScreenDC);
                return Image{};
            }

            HGDIOBJ hOld = SelectObject(hMemoryDC, hBitmap);
            BitBlt(hMemoryDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY);

            // Set alpha channel to 255 (opaque) since BitBlt might leave it 0
            // but for _SCREENIMAGE QB64PE ignores alpha, however we should set it just in case
            size_t numPixels = (size_t)width * height;
            uint32_t *p32 = static_cast<uint32_t *>(pixels);
            for (size_t i = 0; i < numPixels; ++i) {
                p32[i] |= 0xFF000000;
            }

            void *buffer = std::malloc(numPixels * 4);
            if (buffer) {
                std::memcpy(buffer, pixels, numPixels * 4);
            }

            SelectObject(hMemoryDC, hOld);
            DeleteObject(hBitmap);
            DeleteDC(hMemoryDC);
            ReleaseDC(nullptr, hScreenDC);

            if (!buffer)
                return Image{};

            Image img{};
            img.data = buffer;
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            img.owner = std::shared_ptr<void>(buffer, std::free);
            return img;
        }

        void SetFullscreen(int mode, int smooth) {
            State &s = S();
            const int sanitizedMode = (mode == 1 || mode == 2) ? mode : 0;
            const int sanitizedSmooth = (sanitizedMode != 0 && smooth != 0) ? -1 : 0;

            if (s.hwnd == nullptr) {
                Internal::RecordFullscreenState(sanitizedMode, sanitizedSmooth);
                return;
            }

            if (sanitizedMode != 0) {
                if (!s.isFullscreen) {
                    s.savedStyle = s.style;
                    s.savedPlacement.length = sizeof(WINDOWPLACEMENT);
                    GetWindowPlacement(s.hwnd, &s.savedPlacement);
                    s.isFullscreen = true;
                }
                MONITORINFO mi{};
                mi.cbSize = sizeof(MONITORINFO);
                HMONITOR mon = MonitorFromWindow(s.hwnd, MONITOR_DEFAULTTONEAREST);
                if (GetMonitorInfoW(mon, &mi) != 0) {
                    const DWORD fsStyle = s.savedStyle & ~(WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU);
                    s.style = fsStyle;
                    SetWindowLongPtrW(s.hwnd, GWL_STYLE, static_cast<LONG_PTR>(fsStyle));
                    const int monW = mi.rcMonitor.right - mi.rcMonitor.left;
                    const int monH = mi.rcMonitor.bottom - mi.rcMonitor.top;
                    SetWindowPos(s.hwnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, monW, monH, SWP_NOOWNERZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
                    s.width = monW;
                    s.height = monH;
                }
            } else if (s.isFullscreen) {
                s.isFullscreen = false;
                s.style = (s.savedStyle != 0) ? s.savedStyle : StyleForResizable(s.resizable);
                SetWindowLongPtrW(s.hwnd, GWL_STYLE, static_cast<LONG_PTR>(s.style));
                SetWindowPlacement(s.hwnd, &s.savedPlacement);
                SetWindowPos(s.hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
                RECT cr{};
                if (GetClientRect(s.hwnd, &cr) != 0) {
                    s.width = cr.right - cr.left;
                    s.height = cr.bottom - cr.top;
                }
            }

            Internal::RecordFullscreenState(sanitizedMode, sanitizedSmooth);
        }

        namespace {

            HICON CreateHiconFromBgra(const uint32_t *pixels, int width, int height) {
                if (pixels == nullptr || width <= 0 || height <= 0) {
                    return nullptr;
                }
                BITMAPV5HEADER bi{};
                bi.bV5Size = sizeof(BITMAPV5HEADER);
                bi.bV5Width = width;
                bi.bV5Height = -height;
                bi.bV5Planes = 1;
                bi.bV5BitCount = 32;
                bi.bV5Compression = BI_BITFIELDS;
                bi.bV5RedMask = 0x00FF0000u;
                bi.bV5GreenMask = 0x0000FF00u;
                bi.bV5BlueMask = 0x000000FFu;
                bi.bV5AlphaMask = 0xFF000000u;

                HDC screenDc = GetDC(nullptr);
                void *dibBits = nullptr;
                HBITMAP hbmColor = CreateDIBSection(screenDc, reinterpret_cast<BITMAPINFO *>(&bi), DIB_RGB_COLORS, &dibBits, nullptr, 0);
                ReleaseDC(nullptr, screenDc);
                if (hbmColor == nullptr || dibBits == nullptr) {
                    if (hbmColor != nullptr) {
                        DeleteObject(hbmColor);
                    }
                    return nullptr;
                }

                std::memcpy(dibBits, pixels, static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
                HBITMAP hbmMask = CreateBitmap(width, height, 1, 1, nullptr);
                ICONINFO ii{};
                ii.fIcon = TRUE;
                ii.hbmMask = hbmMask;
                ii.hbmColor = hbmColor;
                HICON icon = CreateIconIndirect(&ii);
                DeleteObject(hbmColor);
                if (hbmMask != nullptr) {
                    DeleteObject(hbmMask);
                }
                return icon;
            }

        } // namespace

        void SetIcon(const uint32_t *pixels, int width, int height, const uint32_t *smallPixels, int smallWidth, int smallHeight) {
            State &s = S();
            if (s.hwnd == nullptr) {
                return;
            }
            if (pixels == nullptr || width <= 0 || height <= 0) {
                ResetIcon();
                return;
            }

            HICON big = CreateHiconFromBgra(pixels, width, height);
            HICON small = (smallPixels != nullptr && smallWidth > 0 && smallHeight > 0) ? CreateHiconFromBgra(smallPixels, smallWidth, smallHeight) : nullptr;
            if (small == nullptr && big != nullptr) {
                small = CopyIcon(big);
            }

            if (big != nullptr) {
                SendMessageW(s.hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(big));
                if (s.bigIcon != nullptr) {
                    DestroyIcon(s.bigIcon);
                }
                s.bigIcon = big;
            }
            if (small != nullptr) {
                SendMessageW(s.hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(small));
                if (s.smallIcon != nullptr) {
                    DestroyIcon(s.smallIcon);
                }
                s.smallIcon = small;
            }
        }

        void ResetIcon() {
            State &s = S();
            if (s.hwnd != nullptr) {
                HICON defBig = LoadIconA(nullptr, IDI_APPLICATION);
                SendMessageW(s.hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(defBig));
                SendMessageW(s.hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(defBig));
            }
            if (s.bigIcon != nullptr) {
                DestroyIcon(s.bigIcon);
                s.bigIcon = nullptr;
            }
            if (s.smallIcon != nullptr) {
                DestroyIcon(s.smallIcon);
                s.smallIcon = nullptr;
            }
        }

        void HideCursor() {
            State &s = S();
            s.cursorHidden = true;
            UpdateClientCursor(s);
        }

        void ShowCursor() {
            State &s = S();
            s.cursorHidden = false;
            UpdateClientCursor(s);
        }

        bool IsCursorHidden() {
            return S().cursorHidden;
        }

        void SetMouseLock(bool locked) {
            State &s = S();
            if (s.mouseLocked == locked) {
                return;
            }
            s.mouseLocked = locked;
            if (!s.focused || s.hwnd == nullptr) {
                return;
            }
            if (locked) {
                RECT rect{};
                if (GetClientRect(s.hwnd, &rect)) {
                    POINT ul{rect.left, rect.top};
                    POINT lr{rect.right, rect.bottom};
                    ClientToScreen(s.hwnd, &ul);
                    ClientToScreen(s.hwnd, &lr);
                    RECT clipRect{ul.x, ul.y, lr.x, lr.y};
                    ClipCursor(&clipRect);
                }
            } else {
                ClipCursor(nullptr);
            }
        }

        bool IsMouseLocked() {
            return S().mouseLocked;
        }

        void SetStandardCursor(StandardCursor style) {
            LPCSTR resource = IDC_ARROW;
            switch (style) {
            case StandardCursor::PointingHand:
                resource = IDC_HAND;
                break;
            case StandardCursor::Text:
                resource = IDC_IBEAM;
                break;
            case StandardCursor::Crosshair:
                resource = IDC_CROSS;
                break;
            case StandardCursor::ResizeVertical:
                resource = IDC_SIZENS;
                break;
            case StandardCursor::ResizeHorizontal:
                resource = IDC_SIZEWE;
                break;
            case StandardCursor::ResizeNWSE:
                resource = IDC_SIZENWSE;
                break;
            case StandardCursor::ResizeNESW:
                resource = IDC_SIZENESW;
                break;
            case StandardCursor::Move:
            case StandardCursor::Cycle:
                resource = IDC_SIZEALL;
                break;
            case StandardCursor::Wait:
                resource = IDC_WAIT;
                break;
            case StandardCursor::Help:
                resource = IDC_HELP;
                break;
            case StandardCursor::NotAllowed:
                resource = IDC_NO;
                break;
            case StandardCursor::Arrow:
                break;
            }
            SelectCursor(S(), LoadCursorA(nullptr, resource), false);
        }

        void SetCustomCursor(const uint32_t *pixels, int width, int height, int hotspotX, int hotspotY) {
            if (pixels == nullptr || width <= 0 || height <= 0) {
                SetStandardCursor(StandardCursor::Arrow);
                return;
            }

            BITMAPV5HEADER bi{};
            bi.bV5Size = sizeof(BITMAPV5HEADER);
            bi.bV5Width = width;
            bi.bV5Height = -height;
            bi.bV5Planes = 1;
            bi.bV5BitCount = 32;
            bi.bV5Compression = BI_BITFIELDS;
            bi.bV5RedMask = 0x00FF0000;
            bi.bV5GreenMask = 0x0000FF00;
            bi.bV5BlueMask = 0x000000FF;
            bi.bV5AlphaMask = 0xFF000000;

            HDC hdc = GetDC(nullptr);
            void *bits = nullptr;
            HBITMAP hbmColor = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO *>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
            ReleaseDC(nullptr, hdc);

            if (hbmColor == nullptr || bits == nullptr) {
                DeleteObject(hbmColor);
                return;
            }

            std::memcpy(bits, pixels, static_cast<std::size_t>(width * height * 4));

            HBITMAP hbmMask = CreateBitmap(width, height, 1, 1, nullptr);
            ICONINFO ii{};
            ii.fIcon = FALSE;
            ii.xHotspot = static_cast<DWORD>(hotspotX < 0 ? 0 : (hotspotX >= width ? width - 1 : hotspotX));
            ii.yHotspot = static_cast<DWORD>(hotspotY < 0 ? 0 : (hotspotY >= height ? height - 1 : hotspotY));
            ii.hbmMask = hbmMask;
            ii.hbmColor = hbmColor;
            const HCURSOR cursor = CreateIconIndirect(&ii);
            DeleteObject(hbmMask);
            DeleteObject(hbmColor);

            if (cursor != nullptr) {
                SelectCursor(S(), cursor, true);
            }
        }

        void SetSizeLimits(bool hasMin, int minWidth, int minHeight, bool hasMax, int maxWidth, int maxHeight) {
            State &s = S();
            s.hasMinLimit = hasMin;
            s.minLimitW = minWidth;
            s.minLimitH = minHeight;
            s.hasMaxLimit = hasMax;
            s.maxLimitW = maxWidth;
            s.maxLimitH = maxHeight;
        }

        void SetMousePosition(int x, int y) {
            State &s = S();
            if (s.hwnd != nullptr) {
                POINT pt{x, y};
                ClientToScreen(s.hwnd, &pt);
                SetCursorPos(pt.x, pt.y);
                s.mousePos = Vec2{static_cast<float>(x), static_cast<float>(y)};
            }
        }

        int GetMonitorWidth() {
            return GetSystemMetrics(SM_CXSCREEN);
        }

        int GetMonitorHeight() {
            return GetSystemMetrics(SM_CYSCREEN);
        }

        int GetMonitorRefreshRate() {
            State &s = S();
            HMONITOR hmon = nullptr;
            if (s.hwnd != nullptr) {
                hmon = MonitorFromWindow(s.hwnd, MONITOR_DEFAULTTONEAREST);
            } else {
                POINT pt{0, 0};
                hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
            }
            if (hmon != nullptr) {
                MONITORINFOEXW mi{};
                mi.cbSize = sizeof(MONITORINFOEXW);
                if (GetMonitorInfoW(hmon, &mi)) {
                    DEVMODEW dm{};
                    dm.dmSize = sizeof(DEVMODEW);
                    if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm)) {
                        if (dm.dmDisplayFrequency > 1) {
                            return static_cast<int>(dm.dmDisplayFrequency);
                        }
                    }
                }
            }
            HDC hdc = GetDC(nullptr);
            int rate = GetDeviceCaps(hdc, VREFRESH);
            ReleaseDC(nullptr, hdc);
            if (rate > 1) {
                return rate;
            }
            return 60;
        }

        void *GetHandle(int type) {
            State &s = S();
            switch (type) {
            case 0:
                return reinterpret_cast<void *>(s.hwnd);
            case 1:
                return reinterpret_cast<void *>(s.hdc);
            case 2:
                return reinterpret_cast<void *>(s.hglrc);
            case 3:
                return nullptr;
            default:
                return nullptr;
            }
        }

        void *GetProcAddress(const char *name) {
            State &s = S();
            if (s.hdc == nullptr || name == nullptr) {
                return nullptr;
            }

            void *proc = reinterpret_cast<void *>(wglGetProcAddress(name));
            const uintptr_t procBits = reinterpret_cast<uintptr_t>(proc);
            if (procBits > 3u && proc != reinterpret_cast<void *>(-1)) {
                return proc;
            }

            HMODULE module = GetModuleHandleA("opengl32.dll");
            if (module != nullptr) {
                proc = reinterpret_cast<void *>(::GetProcAddress(module, name));
            }
            return proc;
        }

        bool IsKeyDown(int key) {
            if (key < 0 || static_cast<std::size_t>(key) >= KeyStateCount) {
                return false;
            }
            return S().keyDown.test(static_cast<std::size_t>(key));
        }

        void GetKeysDown(std::bitset<KeyStateCount> &out) {
            out = S().keyDown;
        }

        void GetKeyboardButtonsDown(std::bitset<KeyboardButtonCount> &out) {
            out = S().keyboardButtons;
        }

        bool IsKeyPressed(int key) {
            if (key < 0 || static_cast<std::size_t>(key) >= KeyStateCount) {
                return false;
            }
            State &s = S();
            const std::size_t idx = static_cast<std::size_t>(key);
            if (s.keyPressedEdges.test(idx)) {
                s.keyPressedEdges.reset(idx);
                return true;
            }
            return false;
        }

        int GetKeyPressed() {
            State &s = S();
            if (s.keyPressed.empty()) {
                return 0;
            }
            const int key = s.keyPressed.front();
            s.keyPressed.pop();
            return key;
        }

        int GetCharPressed() {
            State &s = S();
            if (s.charPressed.empty()) {
                return 0;
            }
            const int ch = s.charPressed.front();
            s.charPressed.pop();
            return ch;
        }

        bool GetCapsLockState() {
            return (::GetKeyState(VK_CAPITAL) & 1) != 0;
        }

        bool GetNumLockState() {
            return (::GetKeyState(VK_NUMLOCK) & 1) != 0;
        }

        bool GetScrollLockState() {
            return (::GetKeyState(VK_SCROLL) & 1) != 0;
        }

        Vec2 GetMousePosition() {
            return S().mousePos;
        }

        Vec2 GetMouseDelta() {
            State &s = S();
            Vec2 d{s.mouseDeltaX, s.mouseDeltaY};
            s.mouseDeltaX = 0.0f;
            s.mouseDeltaY = 0.0f;
            return d;
        }

        float GetMouseWheelMove(int axis) {
            State &s = S();
            if (axis == 1) {
                const float wheel = s.mouseHWheel;
                s.mouseHWheel = 0.0f;
                return wheel;
            }
            const float wheel = s.mouseWheel;
            s.mouseWheel = 0.0f;
            return wheel;
        }

        bool IsMouseButtonDown(int button) {
            if (button < 0 || static_cast<std::size_t>(button) >= MouseButtonCount) {
                return false;
            }
            return S().mouseDown[static_cast<std::size_t>(button)];
        }

        bool IsMouseButtonPressed(int button) {
            if (button < 0 || static_cast<std::size_t>(button) >= MouseButtonCount) {
                return false;
            }
            State &s = S();
            auto it = std::find(s.mousePressed.begin(), s.mousePressed.end(), button);
            if (it != s.mousePressed.end()) {
                s.mousePressed.erase(it);
                return true;
            }
            return false;
        }

        bool IsMouseButtonReleased(int button) {
            if (button < 0 || static_cast<std::size_t>(button) >= MouseButtonCount) {
                return false;
            }
            State &s = S();
            auto it = std::find(s.mouseReleased.begin(), s.mouseReleased.end(), button);
            if (it != s.mouseReleased.end()) {
                s.mouseReleased.erase(it);
                return true;
            }
            return false;
        }

        namespace {

            struct QbxXinputGamepad {
                WORD wButtons;
                BYTE bLeftTrigger;
                BYTE bRightTrigger;
                SHORT sThumbLX;
                SHORT sThumbLY;
                SHORT sThumbRX;
                SHORT sThumbRY;
            };

            struct QbxXinputState {
                DWORD dwPacketNumber;
                QbxXinputGamepad Gamepad;
            };

            using PFN_XInputGetState = DWORD(WINAPI *)(DWORD dwUserIndex, QbxXinputState *pState);

            PFN_XInputGetState LoadXInputProc() {
                static bool attempted = false;
                static PFN_XInputGetState proc = nullptr;
                if (attempted) {
                    return proc;
                }
                attempted = true;
                static const char *const kDlls[] = {"xinput1_4.dll", "xinput9_1_0.dll", "xinput1_3.dll"};
                for (const char *dll : kDlls) {
                    if (HMODULE mod = LoadLibraryA(dll)) {
                        proc = reinterpret_cast<PFN_XInputGetState>(::GetProcAddress(mod, "XInputGetState"));
                        if (proc != nullptr) {
                            return proc;
                        }
                    }
                }
                return nullptr;
            }

            float NormalizeThumbAxis(SHORT val) {
                if (val >= 0) {
                    return static_cast<float>(val) / 32767.0f;
                }
                return std::max(-1.0f, static_cast<float>(val) / 32768.0f);
            }

            float NormalizeWinMMRange(DWORD val, UINT minVal, UINT maxVal) {
                if (maxVal <= minVal) {
                    return 0.0f;
                }
                const float norm = (static_cast<float>(val - minVal) / static_cast<float>(maxVal - minVal)) * 2.0f - 1.0f;
                return std::clamp(norm, -1.0f, 1.0f);
            }

        } // namespace

        void PollGamepads() {
            State &s = S();
            const uint32_t probeTick = s.gamepadProbeCounter++;
            const bool shouldProbeDisconnected = (probeTick == 0) || ((probeTick % 30) == 0);
            PFN_XInputGetState xinputGetState = LoadXInputProc();

            std::size_t slotIdx = 0;
            if (xinputGetState != nullptr) {
                for (DWORD user = 0; user < 4 && slotIdx < s.gamepads.size(); ++user) {
                    auto &slot = s.gamepads[slotIdx];
                    if (!slot.available && !shouldProbeDisconnected) {
                        ++slotIdx;
                        continue;
                    }
                    QbxXinputState xstate{};
                    if (xinputGetState(user, &xstate) == ERROR_SUCCESS) {
                        slot.available = true;
                        slot.isXInput = true;
                        slot.port = user;
                        if (slot.name.empty()) {
                            slot.name = "XInput Controller " + std::to_string(user + 1);
                        }
                        slot.axisCount = 6;
                        slot.buttonCount = 14;
                        slot.axes[0] = NormalizeThumbAxis(xstate.Gamepad.sThumbLX);
                        slot.axes[1] = -NormalizeThumbAxis(xstate.Gamepad.sThumbLY);
                        slot.axes[2] = NormalizeThumbAxis(xstate.Gamepad.sThumbRX);
                        slot.axes[3] = -NormalizeThumbAxis(xstate.Gamepad.sThumbRY);
                        slot.axes[4] = static_cast<float>(xstate.Gamepad.bLeftTrigger) / 255.0f;
                        slot.axes[5] = static_cast<float>(xstate.Gamepad.bRightTrigger) / 255.0f;

                        static constexpr WORD kXInputMasks[14] = {
                            0x1000, // A
                            0x2000, // B
                            0x4000, // X
                            0x8000, // Y
                            0x0100, // LB
                            0x0200, // RB
                            0x0020, // BACK
                            0x0010, // START
                            0x0040, // LTHUMB
                            0x0080, // RTHUMB
                            0x0001, // DPAD UP
                            0x0002, // DPAD DOWN
                            0x0004, // DPAD LEFT
                            0x0008, // DPAD RIGHT
                        };
                        for (int b = 0; b < 14; ++b) {
                            const bool down = (xstate.Gamepad.wButtons & kXInputMasks[b]) != 0;
                            if (down && !slot.prevButtons[b] && s.gamepadButtonPressed.size() < 128) {
                                s.gamepadButtonPressed.push(b + 1);
                            }
                            slot.prevButtons[b] = down;
                            slot.buttons[b] = down;
                        }
                        ++slotIdx;
                    } else if (slot.isXInput) {
                        slot = State::GamepadSlot{};
                        ++slotIdx;
                    }
                }
            }

            if (slotIdx < s.gamepads.size() && shouldProbeDisconnected) {
                const UINT numDevs = joyGetNumDevs();
                for (UINT jid = 0; jid < numDevs && slotIdx < s.gamepads.size(); ++jid) {
                    JOYCAPSA caps{};
                    if (joyGetDevCapsA(jid, &caps, sizeof(caps)) != JOYERR_NOERROR) {
                        continue;
                    }
                    // Skip XInput devices reported as Microsoft Xbox drivers when XInput already handles them.
                    if (xinputGetState != nullptr && caps.wMid == 0x045E) {
                        continue;
                    }
                    JOYINFOEX ji{};
                    ji.dwSize = sizeof(ji);
                    ji.dwFlags = JOY_RETURNALL;
                    if (joyGetPosEx(jid, &ji) == JOYERR_NOERROR) {
                        auto &slot = s.gamepads[slotIdx];
                        slot.available = true;
                        slot.isXInput = false;
                        slot.port = jid;
                        slot.name = caps.szPname[0] != '\0' ? caps.szPname : ("Controller " + std::to_string(jid + 1));
                        slot.axisCount = std::min<int>(static_cast<int>(caps.wNumAxes), 6);
                        slot.buttonCount = std::min<int>(static_cast<int>(caps.wNumButtons), 32);
                        if (slot.axisCount > 0)
                            slot.axes[0] = NormalizeWinMMRange(ji.dwXpos, caps.wXmin, caps.wXmax);
                        if (slot.axisCount > 1)
                            slot.axes[1] = NormalizeWinMMRange(ji.dwYpos, caps.wYmin, caps.wYmax);
                        if (slot.axisCount > 2)
                            slot.axes[2] = NormalizeWinMMRange(ji.dwZpos, caps.wZmin, caps.wZmax);
                        if (slot.axisCount > 3)
                            slot.axes[3] = NormalizeWinMMRange(ji.dwRpos, caps.wRmin, caps.wRmax);
                        if (slot.axisCount > 4)
                            slot.axes[4] = NormalizeWinMMRange(ji.dwUpos, caps.wUmin, caps.wUmax);
                        if (slot.axisCount > 5)
                            slot.axes[5] = NormalizeWinMMRange(ji.dwVpos, caps.wVmin, caps.wVmax);
                        for (int b = 0; b < slot.buttonCount; ++b) {
                            const bool down = (ji.dwButtons & (1u << b)) != 0;
                            if (down && !slot.prevButtons[b] && s.gamepadButtonPressed.size() < 128) {
                                s.gamepadButtonPressed.push(b + 1);
                            }
                            slot.prevButtons[b] = down;
                            slot.buttons[b] = down;
                        }
                        ++slotIdx;
                    }
                }
            }
        }

        bool IsGamepadAvailable(int gamepad) {
            State &s = S();
            if (gamepad < 0 || static_cast<std::size_t>(gamepad) >= s.gamepads.size()) {
                return false;
            }
            return s.gamepads[static_cast<std::size_t>(gamepad)].available;
        }

        const char *GetGamepadName(int gamepad) {
            State &s = S();
            if (!IsGamepadAvailable(gamepad)) {
                return nullptr;
            }
            return s.gamepads[static_cast<std::size_t>(gamepad)].name.c_str();
        }

        int GetGamepadButtonCount(int gamepad) {
            State &s = S();
            if (!IsGamepadAvailable(gamepad)) {
                return 0;
            }
            return s.gamepads[static_cast<std::size_t>(gamepad)].buttonCount;
        }

        int GetGamepadAxisCount(int gamepad) {
            State &s = S();
            if (!IsGamepadAvailable(gamepad)) {
                return 0;
            }
            return s.gamepads[static_cast<std::size_t>(gamepad)].axisCount;
        }

        bool IsGamepadButtonDown(int gamepad, int button) {
            State &s = S();
            if (!IsGamepadAvailable(gamepad) || button < 0 || button >= 32) {
                return false;
            }
            const auto &slot = s.gamepads[static_cast<std::size_t>(gamepad)];
            if (button >= slot.buttonCount) {
                return false;
            }
            return slot.buttons[static_cast<std::size_t>(button)];
        }

        float GetGamepadAxisMovement(int gamepad, int axis) {
            State &s = S();
            if (!IsGamepadAvailable(gamepad) || axis < 0 || axis >= 8) {
                return 0.0f;
            }
            const auto &slot = s.gamepads[static_cast<std::size_t>(gamepad)];
            if (axis >= slot.axisCount) {
                return 0.0f;
            }
            return slot.axes[static_cast<std::size_t>(axis)];
        }

        int GetGamepadButtonPressed() {
            State &s = S();
            if (s.gamepadButtonPressed.empty()) {
                return 0;
            }
            const int btn = s.gamepadButtonPressed.front();
            s.gamepadButtonPressed.pop();
            return btn;
        }

        void SetAcceptFileDrop(bool enabled) {
            State &s = S();
            if (s.hwnd != nullptr) {
                DragAcceptFiles(s.hwnd, enabled ? TRUE : FALSE);
            }
        }

        std::vector<std::string> TakeDroppedFiles() {
            State &s = S();
            std::lock_guard<std::mutex> lock(s.dropMtx);
            std::vector<std::string> out = std::move(s.droppedFiles);
            s.droppedFiles.clear();
            return out;
        }

    } // namespace Window
} // namespace QBX

#endif // defined(_WIN32)
