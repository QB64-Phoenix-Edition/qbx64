// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_window.hpp"
#include "qbx_window_common.hpp"

#if defined(__linux__)

#    include <X11/X.h>
#    include <X11/XKBlib.h>
#    include <X11/Xatom.h>
#    include <X11/Xlib.h>
#    include <X11/Xutil.h>
#    include <X11/cursorfont.h>
#    include <X11/keysym.h>

#    include <GL/gl.h>
#    include <GL/glx.h>
#    include <GL/glxext.h>

#    include <algorithm>
#    include <array>
#    include <cerrno>
#    include <cstdlib>
#    include <cstring>
#    include <deque>
#    include <dlfcn.h>
#    include <fcntl.h>
#    include <linux/joystick.h>
#    include <mutex>
#    include <optional>
#    include <queue>
#    include <string>
#    include <unistd.h>
#    include <vector>

namespace QBX {
    namespace Window {

        namespace {

            constexpr std::size_t MouseButtonCount = 3;

            struct State {
                Display *display = nullptr;
                ::Window window = 0;
                GLXContext glxContext = nullptr;
                Atom wmDelete = 0;
                Atom wmState = 0;
                Atom wmStateHidden = 0;
                Atom wmStateFullscreen = 0;
                Atom wmIcon = 0;
                Atom wmChangeState = 0;
                Atom xdndAware = 0;
                Atom xdndEnter = 0;
                Atom xdndPosition = 0;
                Atom xdndStatus = 0;
                Atom xdndDrop = 0;
                Atom xdndFinished = 0;
                Atom xdndSelection = 0;
                Atom xdndActionCopy = 0;
                Atom xdndUriList = 0;
                ::Window xdndSource = 0;
                std::mutex dropMtx;
                std::vector<std::string> droppedFiles;
                int width = 0;
                int height = 0;
                bool shouldClose = false;
                bool focused = false;
                bool minimized = false;
                bool hidden = false;
                bool resizable = true;
                bool cursorHidden = false;
                bool mouseLocked = false;
                Cursor hiddenCursor = 0;
                Cursor defaultCursor = 0;
                Cursor selectedCursor = 0;
                std::optional<StandardCursor> selectedStyle = StandardCursor::Arrow;

                std::bitset<KeyStateCount> keyDown{};
                std::bitset<KeyStateCount> keyPressedEdges{};
                std::bitset<KeyboardButtonCount> keyboardButtons{};
                std::queue<int> keyPressed;
                std::queue<int> charPressed;

                Vec2 mousePos{};
                float mouseDeltaX = 0.0f;
                float mouseDeltaY = 0.0f;
                int lastMotionX = -1;
                int lastMotionY = -1;
                bool ignoreNextWarpDelta = false;
                float mouseWheel = 0.0f;
                float mouseHWheel = 0.0f;
                std::array<bool, MouseButtonCount> mouseDown{};
                std::deque<int> mousePressed;
                std::deque<int> mouseReleased;

                struct GamepadSlot {
                    int fd = -1;
                    bool available = false;
                    std::string name;
                    int axisCount = 0;
                    int buttonCount = 0;
                    std::array<float, 8> axes{};
                    std::array<bool, 32> buttons{};
                };

                std::array<GamepadSlot, 4> gamepads{};
                std::queue<int> gamepadButtonPressed;
                uint32_t gamepadProbeCounter = 0;
            };

            State &S() {
                static State s;
                return s;
            }

            void *XcursorLibrary() {
                static void *library = dlopen("libXcursor.so.1", RTLD_LAZY);
                return library;
            }

            void ApplyCursor(const State &s) {
                if (s.display == nullptr || s.window == 0) {
                    return;
                }
                const Cursor visible = s.selectedCursor != 0 ? s.selectedCursor : s.defaultCursor;
                XDefineCursor(s.display, s.window, s.cursorHidden ? s.hiddenCursor : visible);
                XFlush(s.display);
            }

            void SelectCursor(State &s, Cursor cursor, std::optional<StandardCursor> style) {
                const Cursor previous = s.selectedCursor;
                s.selectedCursor = cursor;
                s.selectedStyle = style;
                ApplyCursor(s);
                if (previous != 0) {
                    XFreeCursor(s.display, previous);
                }
            }

            int MapKeysym(KeySym keysym) {
                // Printable ASCII range (space .. tilde), including digits and symbols.
                if (keysym >= XK_space && keysym <= XK_asciitilde) {
                    return static_cast<int>(keysym);
                }

                // Letters: treat both cases as the uppercase ASCII code expected by
                // the input layer. The character queue gets the real Unicode/ASCII char.
                if (keysym >= XK_a && keysym <= XK_z) {
                    return 'A' + static_cast<int>(keysym - XK_a);
                }
                if (keysym >= XK_A && keysym <= XK_Z) {
                    return static_cast<int>(keysym);
                }

                switch (keysym) {
                case XK_Escape:
                    return 27;
                case XK_Return:
                case XK_KP_Enter:
                    return 13;
                case XK_Tab:
                case XK_ISO_Left_Tab:
                    return 9;
                case XK_BackSpace:
                    return 8;
                case XK_Insert:
                    return 20992;
                case XK_Delete:
                    return 21248;
                case XK_Right:
                    return 19712;
                case XK_Left:
                    return 19200;
                case XK_Down:
                    return 20480;
                case XK_Up:
                    return 18432;
                case XK_Page_Up:
                    return 18688;
                case XK_Page_Down:
                    return 20736;
                case XK_Home:
                    return 18176;
                case XK_End:
                    return 20224;
                case XK_Caps_Lock:
                    return 280;
                case XK_Scroll_Lock:
                    return 281;
                case XK_Num_Lock:
                    return 282;
                case XK_Print:
                    return 283;
                case XK_Pause:
                    return 284;
                case XK_F1:
                    return 15104;
                case XK_F2:
                    return 15360;
                case XK_F3:
                    return 15616;
                case XK_F4:
                    return 15872;
                case XK_F5:
                    return 16128;
                case XK_F6:
                    return 16384;
                case XK_F7:
                    return 16640;
                case XK_F8:
                    return 16896;
                case XK_F9:
                    return 17152;
                case XK_F10:
                    return 17408;
                case XK_F11:
                    return 34048;
                case XK_F12:
                    return 34304;
                case XK_Shift_L:
                    return 100304;
                case XK_Shift_R:
                    return 100303;
                case XK_Control_L:
                    return 100306;
                case XK_Control_R:
                    return 100305;
                case XK_Alt_L:
                    return 100308;
                case XK_Alt_R:
                    return 100307;
                case XK_Super_L:
                    return 100310;
                case XK_Super_R:
                    return 100309;
                case XK_Menu:
                    return 348;
                case XK_KP_0:
                    return '0';
                case XK_KP_1:
                    return '1';
                case XK_KP_2:
                    return '2';
                case XK_KP_3:
                    return '3';
                case XK_KP_4:
                    return '4';
                case XK_KP_5:
                    return '5';
                case XK_KP_6:
                    return '6';
                case XK_KP_7:
                    return '7';
                case XK_KP_8:
                    return '8';
                case XK_KP_9:
                    return '9';
                case XK_KP_Decimal:
                    return '.';
                case XK_KP_Divide:
                    return '/';
                case XK_KP_Multiply:
                    return '*';
                case XK_KP_Subtract:
                    return '-';
                case XK_KP_Add:
                    return '+';
                case XK_KP_Equal:
                    return 335;
                default:
                    return 0;
                }
            }

            int MapXKeyEventToButton0(const XKeyEvent &ev, KeySym rawSym) {
                switch (rawSym) {
                case XK_KP_Enter:
                    return 256 + 0x1C;
                case XK_Control_R:
                    return 256 + 0x1D;
                case XK_KP_Divide:
                    return 256 + 0x35;
                case XK_Print:
                    return 0x54;
                case XK_Alt_R:
                case XK_ISO_Level3_Shift:
                    return 256 + 0x38;
                case XK_Pause:
                    return 0x45;
                case XK_Home:
                    return 256 + 0x47;
                case XK_Up:
                    return 256 + 0x48;
                case XK_Page_Up:
                    return 256 + 0x49;
                case XK_Left:
                    return 256 + 0x4B;
                case XK_Right:
                    return 256 + 0x4D;
                case XK_End:
                    return 256 + 0x4F;
                case XK_Down:
                    return 256 + 0x50;
                case XK_Page_Down:
                    return 256 + 0x51;
                case XK_Insert:
                    return 256 + 0x52;
                case XK_Delete:
                    return 256 + 0x53;
                case XK_Super_L:
                    return 256 + 0x5B;
                case XK_Super_R:
                    return 256 + 0x5C;
                case XK_Menu:
                    return 256 + 0x5D;
                default:
                    break;
                }
                // Linux/X11 evdev keycodes match AT Set-1 scancodes with an offset of 8 for keys 1..88.
                const int evdev = static_cast<int>(ev.keycode) - 8;
                if (evdev >= 1 && evdev <= 88) {
                    return evdev;
                }
                return -1;
            }

            void SetKeyboardButton(int button0, bool down) {
                if (button0 >= 0 && static_cast<std::size_t>(button0) < KeyboardButtonCount) {
                    S().keyboardButtons.set(static_cast<std::size_t>(button0), down);
                }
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
                s.lastMotionX = -1;
                s.lastMotionY = -1;
                s.ignoreNextWarpDelta = false;
                s.mouseWheel = 0.0f;
                s.mouseHWheel = 0.0f;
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

            void ProcessKeyEvent(const XKeyEvent &ev, bool down) {
                State &s = S();
                const KeySym rawSym = (ev.display != nullptr) ? XkbKeycodeToKeysym(ev.display, static_cast<KeyCode>(ev.keycode), 0, 0) : 0;
                SetKeyboardButton(MapXKeyEventToButton0(ev, rawSym), down);
                char buffer[32] = {};
                KeySym keysym = 0;
                int len = XLookupString(const_cast<XKeyEvent *>(&ev), buffer, sizeof(buffer) - 1, &keysym, nullptr);

                if (down && (ev.state & Mod1Mask) != 0 && (keysym == XK_Return || keysym == XK_KP_Enter)) {
                    if (Internal::TryCycleFullscreen()) {
                        return;
                    }
                }

                int key = MapKeysym(keysym);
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

                if (down && len > 0) {
                    unsigned char ch = static_cast<unsigned char>(buffer[0]);
                    if (ch != 0) {
                        s.charPressed.push(static_cast<int>(ch));
                    }
                }
            }

            void ProcessButtonEvent(unsigned int button, bool down) {
                State &s = S();
                int index = -1;
                if (button == Button1) {
                    index = 0;
                } else if (button == Button2) {
                    index = 2; // X11 button 2 is middle.
                } else if (button == Button3) {
                    index = 1; // X11 button 3 is right.
                } else if (button == Button4 || button == Button5) {
                    if (down) {
                        s.mouseWheel += (button == Button4) ? 1.0f : -1.0f;
                    }
                    return;
                } else if (button == 6 || button == 7) {
                    if (down) {
                        s.mouseHWheel += (button == 7) ? 1.0f : -1.0f;
                    }
                    return;
                }

                if (index >= 0 && static_cast<std::size_t>(index) < MouseButtonCount) {
                    s.mouseDown[static_cast<std::size_t>(index)] = down;
                    if (down) {
                        s.mousePressed.push_back(index);
                    } else {
                        s.mouseReleased.push_back(index);
                    }
                }
            }

            void UpdateSizeFromAttributes() {
                State &s = S();
                if (s.display == nullptr || s.window == 0) {
                    return;
                }
                XWindowAttributes attrs;
                if (XGetWindowAttributes(s.display, s.window, &attrs) != 0) {
                    s.width = attrs.width;
                    s.height = attrs.height;
                }
            }

            GLXContext CreateGlContext(Display *display, int screen, GLXFBConfig fbConfig) {
                (void)screen;
                // Prefer glXCreateContextAttribsARB for a 2.1 compatibility profile.
                // The fixed-function immediate-mode pipeline used by the renderer is
                // common to OpenGL 2.1 on Linux, macOS, and Windows.
                PFNGLXCREATECONTEXTATTRIBSARBPROC createContextAttribs =
                    reinterpret_cast<PFNGLXCREATECONTEXTATTRIBSARBPROC>(glXGetProcAddress(reinterpret_cast<const GLubyte *>("glXCreateContextAttribsARB")));

                if (createContextAttribs != nullptr) {
                    constexpr int major = 2;
                    constexpr int minor = 1;
                    int attribs[] = {GLX_CONTEXT_MAJOR_VERSION_ARB,
                                     major,
                                     GLX_CONTEXT_MINOR_VERSION_ARB,
                                     minor,
                                     GLX_CONTEXT_PROFILE_MASK_ARB,
                                     GLX_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
                                     None};

                    GLXContext ctx = createContextAttribs(display, fbConfig, nullptr, True, attribs);
                    if (ctx != nullptr) {
                        return ctx;
                    }
                }

                // Fallback to legacy context creation.
                return glXCreateNewContext(display, fbConfig, GLX_RGBA_TYPE, nullptr, True);
            }

        } // namespace

        bool Initialize(int width, int height, const std::string &title, bool hidden, bool resizable) {
            State &s = S();
            if (s.display != nullptr) {
                return true;
            }

            s.display = XOpenDisplay(nullptr);
            if (s.display == nullptr) {
                return false;
            }

            const int screen = DefaultScreen(s.display);
            int glxMajor = 0;
            int glxMinor = 0;
            glXQueryVersion(s.display, &glxMajor, &glxMinor);
            if (glxMajor == 0 && glxMinor == 0) {
                XCloseDisplay(s.display);
                s.display = nullptr;
                return false;
            }

            int visualAttribs[] = {GLX_X_RENDERABLE,
                                   True,
                                   GLX_DRAWABLE_TYPE,
                                   GLX_WINDOW_BIT,
                                   GLX_RENDER_TYPE,
                                   GLX_RGBA_BIT,
                                   GLX_X_VISUAL_TYPE,
                                   GLX_TRUE_COLOR,
                                   GLX_RED_SIZE,
                                   8,
                                   GLX_GREEN_SIZE,
                                   8,
                                   GLX_BLUE_SIZE,
                                   8,
                                   GLX_ALPHA_SIZE,
                                   8,
                                   GLX_DEPTH_SIZE,
                                   24,
                                   GLX_STENCIL_SIZE,
                                   8,
                                   GLX_DOUBLEBUFFER,
                                   True,
                                   None};

            int fbCount = 0;
            GLXFBConfig *fbConfigs = glXChooseFBConfig(s.display, screen, visualAttribs, &fbCount);
            if (fbConfigs == nullptr || fbCount == 0) {
                XCloseDisplay(s.display);
                s.display = nullptr;
                return false;
            }

            GLXFBConfig fbConfig = fbConfigs[0];
            XFree(fbConfigs);

            XVisualInfo *visual = glXGetVisualFromFBConfig(s.display, fbConfig);
            if (visual == nullptr) {
                XCloseDisplay(s.display);
                s.display = nullptr;
                return false;
            }

            Colormap colormap = XCreateColormap(s.display, RootWindow(s.display, visual->screen), visual->visual, AllocNone);

            XSetWindowAttributes setAttribs;
            setAttribs.colormap = colormap;
            setAttribs.event_mask = ExposureMask | StructureNotifyMask | SubstructureNotifyMask | KeyPressMask | KeyReleaseMask | PointerMotionMask |
                                    ButtonPressMask | ButtonReleaseMask | EnterWindowMask | LeaveWindowMask | FocusChangeMask | PropertyChangeMask;

            s.window = XCreateWindow(s.display, RootWindow(s.display, screen), 0, 0, static_cast<unsigned int>(width), static_cast<unsigned int>(height), 0,
                                     visual->depth, InputOutput, visual->visual, CWColormap | CWEventMask, &setAttribs);

            XFree(visual);

            if (s.window == 0) {
                XCloseDisplay(s.display);
                s.display = nullptr;
                return false;
            }

            s.glxContext = CreateGlContext(s.display, screen, fbConfig);
            if (s.glxContext == nullptr) {
                XDestroyWindow(s.display, s.window);
                XCloseDisplay(s.display);
                s.display = nullptr;
                s.window = 0;
                return false;
            }

            s.wmDelete = XInternAtom(s.display, "WM_DELETE_WINDOW", False);
            s.wmState = XInternAtom(s.display, "_NET_WM_STATE", False);
            s.wmStateHidden = XInternAtom(s.display, "_NET_WM_STATE_HIDDEN", False);
            s.wmStateFullscreen = XInternAtom(s.display, "_NET_WM_STATE_FULLSCREEN", False);
            s.wmIcon = XInternAtom(s.display, "_NET_WM_ICON", False);
            s.wmChangeState = XInternAtom(s.display, "WM_STATE", False);
            s.xdndAware = XInternAtom(s.display, "XdndAware", False);
            s.xdndEnter = XInternAtom(s.display, "XdndEnter", False);
            s.xdndPosition = XInternAtom(s.display, "XdndPosition", False);
            s.xdndStatus = XInternAtom(s.display, "XdndStatus", False);
            s.xdndDrop = XInternAtom(s.display, "XdndDrop", False);
            s.xdndFinished = XInternAtom(s.display, "XdndFinished", False);
            s.xdndSelection = XInternAtom(s.display, "XdndSelection", False);
            s.xdndActionCopy = XInternAtom(s.display, "XdndActionCopy", False);
            s.xdndUriList = XInternAtom(s.display, "text/uri-list", False);
            XSetWMProtocols(s.display, s.window, &s.wmDelete, 1);

            XStoreName(s.display, s.window, title.c_str());

            s.width = width;
            s.height = height;
            s.hidden = hidden;
            s.resizable = resizable;

            if (!hidden) {
                XMapWindow(s.display, s.window);
            }
            s.minimized = false;

            SetResizable(resizable);

            if (glXMakeCurrent(s.display, s.window, s.glxContext) == False) {
                glXDestroyContext(s.display, s.glxContext);
                XDestroyWindow(s.display, s.window);
                XCloseDisplay(s.display);
                s.display = nullptr;
                s.window = 0;
                s.glxContext = nullptr;
                return false;
            }

            // Create a 1x1 fully-transparent pixmap cursor for hiding the pointer.
            Pixmap pixmap = XCreatePixmap(s.display, s.window, 1, 1, 1);
            XGCValues gcValues;
            GC gc = XCreateGC(s.display, pixmap, 0, &gcValues);
            XSetForeground(s.display, gc, 0);
            XDrawPoint(s.display, pixmap, gc, 0, 0);
            XFreeGC(s.display, gc);
            XColor black;
            std::memset(&black, 0, sizeof(black));
            s.hiddenCursor = XCreatePixmapCursor(s.display, pixmap, pixmap, &black, &black, 0, 0);
            XFreePixmap(s.display, pixmap);

            s.defaultCursor = XCreateFontCursor(s.display, XC_left_ptr);
            ApplyCursor(s);

            ResetInput();
            return true;
        }

        bool IsInitialized() {
            return S().display != nullptr;
        }

        void Shutdown() {
            State &s = S();
            if (s.display == nullptr) {
                return;
            }
            SetMouseLock(false);
            if (s.selectedCursor != 0) {
                XFreeCursor(s.display, s.selectedCursor);
                s.selectedCursor = 0;
            }
            s.selectedStyle = StandardCursor::Arrow;

            if (s.hiddenCursor != 0) {
                XFreeCursor(s.display, s.hiddenCursor);
                s.hiddenCursor = 0;
            }
            if (s.defaultCursor != 0) {
                XFreeCursor(s.display, s.defaultCursor);
                s.defaultCursor = 0;
            }

            if (s.glxContext != nullptr) {
                glXMakeCurrent(s.display, None, nullptr);
                glXDestroyContext(s.display, s.glxContext);
                s.glxContext = nullptr;
            }

            if (s.window != 0) {
                XDestroyWindow(s.display, s.window);
                s.window = 0;
            }

            XCloseDisplay(s.display);
            s.display = nullptr;

            for (auto &slot : s.gamepads) {
                if (slot.fd >= 0) {
                    ::close(slot.fd);
                    slot = State::GamepadSlot{};
                }
            }
            s.shouldClose = false;
            s.focused = false;
            s.minimized = false;
            s.hidden = false;
            s.cursorHidden = false;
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
            if (s.display == nullptr) {
                return;
            }

            // Drain any pending X events.
            while (XPending(s.display) > 0) {
                XEvent ev;
                XNextEvent(s.display, &ev);

                switch (ev.type) {
                case KeyPress:
                    ProcessKeyEvent(ev.xkey, true);
                    break;
                case KeyRelease:
                    ProcessKeyEvent(ev.xkey, false);
                    break;
                case ButtonPress:
                    ProcessButtonEvent(ev.xbutton.button, true);
                    s.mousePos.x = static_cast<float>(ev.xbutton.x);
                    s.mousePos.y = static_cast<float>(ev.xbutton.y);
                    break;
                case ButtonRelease:
                    ProcessButtonEvent(ev.xbutton.button, false);
                    s.mousePos.x = static_cast<float>(ev.xbutton.x);
                    s.mousePos.y = static_cast<float>(ev.xbutton.y);
                    break;
                case MotionNotify: {
                    const int curX = ev.xmotion.x;
                    const int curY = ev.xmotion.y;
                    s.mousePos.x = static_cast<float>(curX);
                    s.mousePos.y = static_cast<float>(curY);
                    if (s.ignoreNextWarpDelta) {
                        s.ignoreNextWarpDelta = false;
                        s.lastMotionX = curX;
                        s.lastMotionY = curY;
                        break;
                    }
                    if (s.lastMotionX >= 0 && s.lastMotionY >= 0) {
                        s.mouseDeltaX += static_cast<float>(curX - s.lastMotionX);
                        s.mouseDeltaY += static_cast<float>(curY - s.lastMotionY);
                    }
                    s.lastMotionX = curX;
                    s.lastMotionY = curY;
                    if (IsMouseLocked() && s.focused && s.width > 0 && s.height > 0) {
                        const int cx = s.width / 2;
                        const int cy = s.height / 2;
                        if (curX != cx || curY != cy) {
                            s.ignoreNextWarpDelta = true;
                            XWarpPointer(s.display, None, s.window, 0, 0, 0, 0, cx, cy);
                            XFlush(s.display);
                        }
                    }
                    break;
                }
                case FocusIn:
                    s.focused = true;
                    break;
                case FocusOut:
                    s.focused = false;
                    break;
                case MapNotify:
                    s.minimized = false;
                    s.hidden = false;
                    break;
                case UnmapNotify:
                    s.hidden = true;
                    break;
                case PropertyNotify:
                    if (ev.xproperty.atom == s.wmChangeState && s.wmChangeState != 0) {
                        Atom actualType = None;
                        int actualFormat = 0;
                        unsigned long nItems = 0;
                        unsigned long bytesAfter = 0;
                        unsigned char *prop = nullptr;
                        if (XGetWindowProperty(s.display, s.window, s.wmChangeState, 0, 2, False, s.wmChangeState, &actualType, &actualFormat, &nItems,
                                               &bytesAfter, &prop) == Success &&
                            prop != nullptr) {
                            if (nItems >= 1 && actualFormat == 32) {
                                const long wmStateVal = *reinterpret_cast<long *>(prop);
                                s.minimized = (wmStateVal == IconicState);
                            }
                            XFree(prop);
                        }
                    }
                    break;
                case ConfigureNotify:
                    if (ev.xconfigure.width > 0 && ev.xconfigure.height > 0) {
                        s.width = ev.xconfigure.width;
                        s.height = ev.xconfigure.height;
                    }
                    break;
                case SelectionNotify:
                    if (ev.xselection.selection == s.xdndSelection && ev.xselection.property != None) {
                        Atom actualType = None;
                        int actualFormat = 0;
                        unsigned long nItems = 0;
                        unsigned long bytesAfter = 0;
                        unsigned char *prop = nullptr;
                        if (XGetWindowProperty(s.display, s.window, ev.xselection.property, 0, 1048576L, True, AnyPropertyType, &actualType, &actualFormat,
                                               &nItems, &bytesAfter, &prop) == Success &&
                            prop != nullptr) {
                            const std::string raw(reinterpret_cast<const char *>(prop), nItems);
                            XFree(prop);
                            auto decodeUri = [](const std::string &uri) -> std::string {
                                std::string sPath = uri;
                                if (!sPath.empty() && sPath.back() == '\r') {
                                    sPath.pop_back();
                                }
                                if (sPath.rfind("file://", 0) == 0) {
                                    sPath = sPath.substr(7);
                                    if (sPath.rfind("localhost/", 0) == 0) {
                                        sPath = sPath.substr(9);
                                    }
                                }
                                std::string out;
                                out.reserve(sPath.size());
                                for (std::size_t i = 0; i < sPath.size(); ++i) {
                                    if (sPath[i] == '%' && i + 2 < sPath.size()) {
                                        char hex[3] = {sPath[i + 1], sPath[i + 2], '\0'};
                                        char *endp = nullptr;
                                        unsigned long v = std::strtoul(hex, &endp, 16);
                                        if (endp == hex + 2) {
                                            out.push_back(static_cast<char>(v));
                                            i += 2;
                                            continue;
                                        }
                                    }
                                    out.push_back(sPath[i]);
                                }
                                return out;
                            };
                            std::vector<std::string> parsed;
                            std::size_t pos = 0;
                            while (pos < raw.size()) {
                                std::size_t nl = raw.find('\n', pos);
                                std::string line = (nl == std::string::npos) ? raw.substr(pos) : raw.substr(pos, nl - pos);
                                if (!line.empty() && line[0] != '#') {
                                    std::string decoded = decodeUri(line);
                                    if (!decoded.empty()) {
                                        parsed.push_back(std::move(decoded));
                                    }
                                }
                                if (nl == std::string::npos) {
                                    break;
                                }
                                pos = nl + 1;
                            }
                            if (!parsed.empty()) {
                                std::lock_guard<std::mutex> dlock(s.dropMtx);
                                for (auto &p : parsed) {
                                    s.droppedFiles.push_back(std::move(p));
                                }
                            }
                        }
                        if (s.xdndSource != 0 && s.xdndFinished != 0) {
                            XEvent fin{};
                            fin.xclient.type = ClientMessage;
                            fin.xclient.display = s.display;
                            fin.xclient.window = s.xdndSource;
                            fin.xclient.message_type = s.xdndFinished;
                            fin.xclient.format = 32;
                            fin.xclient.data.l[0] = static_cast<long>(s.window);
                            fin.xclient.data.l[1] = 1;
                            fin.xclient.data.l[2] = static_cast<long>(s.xdndActionCopy);
                            XSendEvent(s.display, s.xdndSource, False, NoEventMask, &fin);
                            XFlush(s.display);
                        }
                    }
                    break;
                case ClientMessage:
                    if (static_cast<Atom>(ev.xclient.message_type) == s.wmDelete) {
                        if (static_cast<Atom>(ev.xclient.data.l[0]) == s.wmDelete) {
                            s.shouldClose = true;
                        }
                    } else if (static_cast<Atom>(ev.xclient.message_type) == s.xdndEnter) {
                        s.xdndSource = static_cast<::Window>(ev.xclient.data.l[0]);
                    } else if (static_cast<Atom>(ev.xclient.message_type) == s.xdndPosition) {
                        ::Window src = static_cast<::Window>(ev.xclient.data.l[0]);
                        s.xdndSource = src;
                        XEvent status{};
                        status.xclient.type = ClientMessage;
                        status.xclient.display = s.display;
                        status.xclient.window = src;
                        status.xclient.message_type = s.xdndStatus;
                        status.xclient.format = 32;
                        status.xclient.data.l[0] = static_cast<long>(s.window);
                        status.xclient.data.l[1] = 1;
                        status.xclient.data.l[2] = 0;
                        status.xclient.data.l[3] = 0;
                        status.xclient.data.l[4] = static_cast<long>(s.xdndActionCopy);
                        XSendEvent(s.display, src, False, NoEventMask, &status);
                        XFlush(s.display);
                    } else if (static_cast<Atom>(ev.xclient.message_type) == s.xdndDrop) {
                        s.xdndSource = static_cast<::Window>(ev.xclient.data.l[0]);
                        Time dropTime = (ev.xclient.data.l[2] != 0) ? static_cast<Time>(ev.xclient.data.l[2]) : CurrentTime;
                        XConvertSelection(s.display, s.xdndSelection, s.xdndUriList, s.xdndSelection, s.window, dropTime);
                        XFlush(s.display);
                    }
                    break;
                default:
                    break;
                }
            }

            // Also check for a close request that may have been sent without an
            // event-mask match.
            XEvent ev;
            while (XCheckTypedWindowEvent(s.display, s.window, ClientMessage, &ev) == True) {
                if (static_cast<Atom>(ev.xclient.message_type) == s.wmDelete) {
                    if (static_cast<Atom>(ev.xclient.data.l[0]) == s.wmDelete) {
                        s.shouldClose = true;
                    }
                }
            }
            PollGamepads();
        }

        void SwapBuffers() {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                glXSwapBuffers(s.display, s.window);
            }
        }

        Vec2 Size() {
            UpdateSizeFromAttributes();
            State &s = S();
            return {static_cast<float>(s.width), static_cast<float>(s.height)};
        }

        Vec2 Position() {
            State &s = S();
            if (s.display == nullptr || s.window == 0) {
                return {};
            }
            XWindowAttributes attrs;
            if (XGetWindowAttributes(s.display, s.window, &attrs) != 0) {
                return {static_cast<float>(attrs.x), static_cast<float>(attrs.y)};
            }
            return {};
        }

        void SetPosition(int x, int y) {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                XMoveWindow(s.display, s.window, x, y);
            }
        }

        void SetSize(int width, int height) {
            State &s = S();
            if (s.display != nullptr && s.window != 0 && width > 0 && height > 0) {
                XResizeWindow(s.display, s.window, static_cast<unsigned int>(width), static_cast<unsigned int>(height));
                s.width = width;
                s.height = height;
            }
        }

        void SetTitle(const std::string &title) {
            State &s = S();
            if (s.display == nullptr || s.window == 0) {
                return;
            }
            XStoreName(s.display, s.window, title.c_str());

            XTextProperty textProp;
            char *name = const_cast<char *>(title.c_str());
            if (XStringListToTextProperty(&name, 1, &textProp) != 0) {
                XSetWMName(s.display, s.window, &textProp);
                XFree(textProp.value);
            }
        }

        void Show() {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                XMapWindow(s.display, s.window);
                s.hidden = false;
                s.minimized = false;
            }
        }

        void Hide() {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                XUnmapWindow(s.display, s.window);
                s.hidden = true;
                s.minimized = false;
            }
        }

        void SetResizable(bool resizable) {
            State &s = S();
            s.resizable = resizable;
            if (s.display == nullptr || s.window == 0) {
                return;
            }

            XSizeHints hints = {};
            hints.flags = PMinSize | PMaxSize;
            if (resizable) {
                hints.min_width = 1;
                hints.min_height = 1;
                hints.max_width = 32767;
                hints.max_height = 32767;
            } else {
                UpdateSizeFromAttributes();
                hints.min_width = s.width;
                hints.min_height = s.height;
                hints.max_width = s.width;
                hints.max_height = s.height;
            }
            XSetWMNormalHints(s.display, s.window, &hints);
        }

        bool IsFocused() {
            return S().focused;
        }

        bool IsMinimized() {
            return S().minimized;
        }

        void Minimize() {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                XIconifyWindow(s.display, s.window, DefaultScreen(s.display));
                XFlush(s.display);
                s.minimized = true;
            }
        }

        void ScreenClick(int x, int y, int button) {
            State &s = S();
            Display *dpy = s.display ? s.display : XOpenDisplay(nullptr);
            if (!dpy) {
                return;
            }
            const bool closeDpy = (dpy != s.display);
            static void *s_xtstLib = dlopen("libXtst.so.6", RTLD_LAZY);
            using XTestFakeMotionFn = int (*)(Display *, int, int, int, unsigned long);
            using XTestFakeButtonFn = int (*)(Display *, unsigned int, Bool, unsigned long);
            auto fakeMotion = s_xtstLib ? reinterpret_cast<XTestFakeMotionFn>(dlsym(s_xtstLib, "XTestFakeMotionEvent")) : nullptr;
            auto fakeButton = s_xtstLib ? reinterpret_cast<XTestFakeButtonFn>(dlsym(s_xtstLib, "XTestFakeButtonEvent")) : nullptr;

            const unsigned int xButton = (button == MouseButtonRight) ? 3u : ((button == MouseButtonMiddle) ? 2u : 1u);
            if (fakeMotion && fakeButton) {
                fakeMotion(dpy, -1, x, y, CurrentTime);
                fakeButton(dpy, xButton, True, CurrentTime);
                fakeButton(dpy, xButton, False, CurrentTime);
                XFlush(dpy);
            } else {
                XWarpPointer(dpy, None, DefaultRootWindow(dpy), 0, 0, 0, 0, x, y);
                XFlush(dpy);
            }
            if (closeDpy) {
                XCloseDisplay(dpy);
            }
        }

        void ScreenMove(int x, int y) {
            State &s = S();
            if (s.display && s.window) {
                XMoveWindow(s.display, s.window, x, y);
                XFlush(s.display);
            }
        }

        void ScreenMoveMiddle() {
            State &s = S();
            if (s.display && s.window) {
                Screen *screen = DefaultScreenOfDisplay(s.display);
                int screen_width = WidthOfScreen(screen);
                int screen_height = HeightOfScreen(screen);

                XWindowAttributes wa;
                XGetWindowAttributes(s.display, s.window, &wa);

                int x = (screen_width - wa.width) / 2;
                int y = (screen_height - wa.height) / 2;

                XMoveWindow(s.display, s.window, x, y);
                XFlush(s.display);
            }
        }

        void ScreenPrint(const QBX::DString &text) {
            if (text.Length() <= 0 || !text.Data()) {
                return;
            }
            State &s = S();
            Display *dpy = s.display ? s.display : XOpenDisplay(nullptr);
            if (!dpy) {
                return;
            }
            const bool closeDpy = (dpy != s.display);
            static void *s_xtstLib = dlopen("libXtst.so.6", RTLD_LAZY);
            using XTestFakeKeyFn = int (*)(Display *, unsigned int, Bool, unsigned long);
            auto fakeKey = s_xtstLib ? reinterpret_cast<XTestFakeKeyFn>(dlsym(s_xtstLib, "XTestFakeKeyEvent")) : nullptr;
            if (fakeKey) {
                const KeyCode shiftCode = XKeysymToKeycode(dpy, XK_Shift_L);
                for (int64_t i = 0; i < text.Length(); ++i) {
                    const unsigned char ch = static_cast<unsigned char>(text.Data()[i]);
                    KeySym sym = NoSymbol;
                    bool needShift = false;
                    if (ch == '\n' || ch == '\r') {
                        sym = XK_Return;
                    } else if (ch == '\t') {
                        sym = XK_Tab;
                    } else if (ch >= 32 && ch <= 126) {
                        sym = static_cast<KeySym>(ch);
                        needShift = (ch >= 'A' && ch <= 'Z') || (std::strchr("~!@#$%^&*()_+{}|:\"<>?", static_cast<int>(ch)) != nullptr);
                    }
                    const KeyCode kc = (sym != NoSymbol) ? XKeysymToKeycode(dpy, sym) : 0;
                    if (kc != 0) {
                        if (needShift && shiftCode != 0) {
                            fakeKey(dpy, shiftCode, True, CurrentTime);
                        }
                        fakeKey(dpy, kc, True, CurrentTime);
                        fakeKey(dpy, kc, False, CurrentTime);
                        if (needShift && shiftCode != 0) {
                            fakeKey(dpy, shiftCode, False, CurrentTime);
                        }
                    }
                }
                XFlush(dpy);
            }
            if (closeDpy) {
                XCloseDisplay(dpy);
            }
        }

        Image ScreenImage(int x, int y, int width, int height) {
            if (width <= 0 || height <= 0) {
                return Image{};
            }
            State &s = S();
            Display *dpy = s.display ? s.display : XOpenDisplay(nullptr);
            if (!dpy) {
                return Image{};
            }
            const bool closeDpy = (dpy != s.display);
            XImage *ximg =
                XGetImage(dpy, DefaultRootWindow(dpy), x, y, static_cast<unsigned int>(width), static_cast<unsigned int>(height), AllPlanes, ZPixmap);
            if (!ximg) {
                if (closeDpy) {
                    XCloseDisplay(dpy);
                }
                return Image{};
            }

            const std::size_t numPixels = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
            uint32_t *buf = static_cast<uint32_t *>(std::malloc(numPixels * sizeof(uint32_t)));
            if (!buf) {
                XDestroyImage(ximg);
                if (closeDpy) {
                    XCloseDisplay(dpy);
                }
                return Image{};
            }

            auto maskShiftAndScale = [](unsigned long mask, int &shift, int &bits) {
                shift = 0;
                bits = 0;
                if (mask == 0) {
                    return;
                }
                while ((mask & 1UL) == 0) {
                    mask >>= 1;
                    ++shift;
                }
                while ((mask & 1UL) != 0) {
                    mask >>= 1;
                    ++bits;
                }
            };
            int rShift = 16, rBits = 8, gShift = 8, gBits = 8, bShift = 0, bBits = 8;
            if (ximg->red_mask || ximg->green_mask || ximg->blue_mask) {
                maskShiftAndScale(ximg->red_mask, rShift, rBits);
                maskShiftAndScale(ximg->green_mask, gShift, gBits);
                maskShiftAndScale(ximg->blue_mask, bShift, bBits);
            }
            auto extractChannel = [](unsigned long px, unsigned long mask, int shift, int bits) -> uint32_t {
                if (mask == 0 || bits <= 0) {
                    return 0;
                }
                unsigned long val = (px & mask) >> shift;
                if (bits < 8) {
                    val = (val << (8 - bits)) | (val >> std::max(0, 2 * bits - 8));
                } else if (bits > 8) {
                    val >>= (bits - 8);
                }
                return static_cast<uint32_t>(val & 0xFFu);
            };

            for (int py = 0; py < height; ++py) {
                for (int px = 0; px < width; ++px) {
                    unsigned long rawPx = XGetPixel(ximg, px, py);
                    const uint32_t r = extractChannel(rawPx, ximg->red_mask, rShift, rBits);
                    const uint32_t g = extractChannel(rawPx, ximg->green_mask, gShift, gBits);
                    const uint32_t b = extractChannel(rawPx, ximg->blue_mask, bShift, bBits);
                    buf[static_cast<std::size_t>(py) * static_cast<std::size_t>(width) + static_cast<std::size_t>(px)] = 0xFF000000u | (r << 16) | (g << 8) | b;
                }
            }

            XDestroyImage(ximg);
            if (closeDpy) {
                XCloseDisplay(dpy);
            }

            Image img{};
            img.data = buf;
            img.width = width;
            img.height = height;
            img.mipmaps = 1;
            img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
            img.owner = std::shared_ptr<void>(buf, std::free);
            return img;
        }

        void SetFullscreen(int mode, int smooth) {
            State &s = S();
            const int sanitizedMode = (mode == 1 || mode == 2) ? mode : 0;
            const int sanitizedSmooth = (sanitizedMode != 0 && smooth != 0) ? -1 : 0;

            if (s.display != nullptr && s.window != 0 && s.wmState != 0 && s.wmStateFullscreen != 0) {
                XEvent xev{};
                xev.xclient.type = ClientMessage;
                xev.xclient.serial = 0;
                xev.xclient.send_event = True;
                xev.xclient.display = s.display;
                xev.xclient.window = s.window;
                xev.xclient.message_type = s.wmState;
                xev.xclient.format = 32;
                xev.xclient.data.l[0] = (sanitizedMode != 0) ? 1 : 0; // _NET_WM_STATE_ADD / REMOVE
                xev.xclient.data.l[1] = static_cast<long>(s.wmStateFullscreen);
                xev.xclient.data.l[2] = 0;
                xev.xclient.data.l[3] = 1;
                XSendEvent(s.display, DefaultRootWindow(s.display), False, SubstructureRedirectMask | SubstructureNotifyMask, &xev);
                XFlush(s.display);
                UpdateSizeFromAttributes();
            }

            Internal::RecordFullscreenState(sanitizedMode, sanitizedSmooth);
        }

        void SetIcon(const uint32_t *pixels, int width, int height, const uint32_t *smallPixels, int smallWidth, int smallHeight) {
            State &s = S();
            if (s.display == nullptr || s.window == 0 || s.wmIcon == 0) {
                return;
            }
            if (pixels == nullptr || width <= 0 || height <= 0) {
                ResetIcon();
                return;
            }

            auto appendImage = [](std::vector<unsigned long> &out, const uint32_t *src, int w, int h) {
                out.push_back(static_cast<unsigned long>(w));
                out.push_back(static_cast<unsigned long>(h));
                const std::size_t count = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
                for (std::size_t i = 0; i < count; ++i) {
                    out.push_back(static_cast<unsigned long>(src[i]));
                }
            };

            std::vector<unsigned long> propData;
            appendImage(propData, pixels, width, height);
            if (smallPixels != nullptr && smallWidth > 0 && smallHeight > 0) {
                appendImage(propData, smallPixels, smallWidth, smallHeight);
            }
            XChangeProperty(s.display, s.window, s.wmIcon, XA_CARDINAL, 32, PropModeReplace, reinterpret_cast<const unsigned char *>(propData.data()),
                            static_cast<int>(propData.size()));
            XFlush(s.display);
        }

        void ResetIcon() {
            State &s = S();
            if (s.display != nullptr && s.window != 0 && s.wmIcon != 0) {
                XDeleteProperty(s.display, s.window, s.wmIcon);
                XFlush(s.display);
            }
        }

        void HideCursor() {
            State &s = S();
            s.cursorHidden = true;
            ApplyCursor(s);
        }

        void ShowCursor() {
            State &s = S();
            s.cursorHidden = false;
            ApplyCursor(s);
        }

        bool IsCursorHidden() {
            return S().cursorHidden;
        }

        void SetMouseLock(bool locked) {
            State &s = S();
            if (s.display == nullptr || s.window == 0 || (!locked && !s.mouseLocked)) {
                return;
            }
            s.mouseLocked = locked;
            if (locked) {
                XGrabPointer(s.display, s.window, True, PointerMotionMask | ButtonPressMask | ButtonReleaseMask, GrabModeAsync, GrabModeAsync, s.window,
                             s.hiddenCursor, CurrentTime);
            } else {
                XUngrabPointer(s.display, CurrentTime);
            }
            XFlush(s.display);
        }

        bool IsMouseLocked() {
            return S().mouseLocked;
        }

        void SetStandardCursor(StandardCursor style) {
            State &s = S();
            if (s.display == nullptr || s.window == 0 || s.selectedStyle == style) {
                return;
            }

            const char *name = nullptr;
            std::optional<unsigned int> fontShape;
            switch (style) {
            case StandardCursor::PointingHand:
                name = "pointer";
                fontShape = XC_hand2;
                break;
            case StandardCursor::Text:
                name = "text";
                fontShape = XC_xterm;
                break;
            case StandardCursor::Crosshair:
                name = "crosshair";
                fontShape = XC_crosshair;
                break;
            case StandardCursor::ResizeVertical:
                name = "ns-resize";
                fontShape = XC_sb_v_double_arrow;
                break;
            case StandardCursor::ResizeHorizontal:
                name = "ew-resize";
                fontShape = XC_sb_h_double_arrow;
                break;
            case StandardCursor::ResizeNWSE:
                name = "nwse-resize";
                fontShape = XC_top_left_corner;
                break;
            case StandardCursor::ResizeNESW:
                name = "nesw-resize";
                fontShape = XC_top_right_corner;
                break;
            case StandardCursor::Move:
                name = "move";
                fontShape = XC_fleur;
                break;
            case StandardCursor::Wait:
                name = "wait";
                fontShape = XC_watch;
                break;
            case StandardCursor::Help:
                name = "help";
                fontShape = XC_question_arrow;
                break;
            case StandardCursor::Cycle:
                name = "exchange";
                fontShape = XC_exchange;
                break;
            case StandardCursor::NotAllowed:
                name = "not-allowed";
                break;
            case StandardCursor::Arrow:
                break;
            }

            Cursor cursor = 0;
            if (name != nullptr) {
                using LoadCursorFn = Cursor (*)(Display *, const char *);
                static const auto loadCursor = XcursorLibrary() ? reinterpret_cast<LoadCursorFn>(dlsym(XcursorLibrary(), "XcursorLibraryLoadCursor")) : nullptr;
                if (loadCursor != nullptr) {
                    cursor = loadCursor(s.display, name);
                }
            }
            if (cursor == 0 && fontShape) {
                cursor = XCreateFontCursor(s.display, *fontShape);
            }
            SelectCursor(s, cursor, style);
        }

        void SetCustomCursor(const uint32_t *pixels, int width, int height, int hotspotX, int hotspotY) {
            State &s = S();
            if (s.display == nullptr || s.window == 0) {
                return;
            }
            if (pixels == nullptr || width <= 0 || height <= 0) {
                SetStandardCursor(StandardCursor::Arrow);
                return;
            }
            hotspotX = std::clamp(hotspotX, 0, width - 1);
            hotspotY = std::clamp(hotspotY, 0, height - 1);

            struct XcursorImageABI {
                uint32_t version;
                uint32_t size;
                uint32_t width;
                uint32_t height;
                uint32_t xhot;
                uint32_t yhot;
                uint32_t delay;
                uint32_t *pixels;
            };

            void *library = XcursorLibrary();
            using XcursorCreateFn = XcursorImageABI *(*)(int, int);
            using XcursorLoadFn = Cursor (*)(Display *, const XcursorImageABI *);
            using XcursorDestroyFn = void (*)(XcursorImageABI *);
            static const auto xcCreate = library ? reinterpret_cast<XcursorCreateFn>(dlsym(library, "XcursorImageCreate")) : nullptr;
            static const auto xcLoad = library ? reinterpret_cast<XcursorLoadFn>(dlsym(library, "XcursorImageLoadCursor")) : nullptr;
            static const auto xcDestroy = library ? reinterpret_cast<XcursorDestroyFn>(dlsym(library, "XcursorImageDestroy")) : nullptr;

            if (xcCreate && xcLoad && xcDestroy) {
                if (XcursorImageABI *xcImg = xcCreate(width, height)) {
                    xcImg->xhot = static_cast<uint32_t>(hotspotX);
                    xcImg->yhot = static_cast<uint32_t>(hotspotY);
                    xcImg->delay = 0;
                    std::memcpy(xcImg->pixels, pixels, static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * sizeof(uint32_t));
                    Cursor argbCursor = xcLoad(s.display, xcImg);
                    xcDestroy(xcImg);
                    if (argbCursor != 0) {
                        SelectCursor(s, argbCursor, std::nullopt);
                        return;
                    }
                }
            }

            int bytesPerRow = (width + 7) / 8;
            std::vector<char> srcBits(static_cast<std::size_t>(bytesPerRow * height), 0);
            std::vector<char> maskBits(static_cast<std::size_t>(bytesPerRow * height), 0);

            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    uint32_t p = pixels[y * width + x];
                    uint8_t a = static_cast<uint8_t>((p >> 24) & 0xFF);
                    uint8_t r = static_cast<uint8_t>((p >> 16) & 0xFF);
                    uint8_t g = static_cast<uint8_t>((p >> 8) & 0xFF);
                    uint8_t b = static_cast<uint8_t>(p & 0xFF);
                    int lum = (r * 299 + g * 587 + b * 114) / 1000;

                    int byteIdx = y * bytesPerRow + (x / 8);
                    int bitIdx = x % 8;

                    if (a >= 128) {
                        maskBits[byteIdx] |= (1 << bitIdx);
                        if (lum >= 128) {
                            srcBits[byteIdx] |= (1 << bitIdx);
                        }
                    }
                }
            }

            Pixmap srcPix = XCreateBitmapFromData(s.display, s.window, srcBits.data(), width, height);
            Pixmap maskPix = XCreateBitmapFromData(s.display, s.window, maskBits.data(), width, height);

            XColor white;
            std::memset(&white, 0, sizeof(white));
            white.red = white.green = white.blue = 0xFFFF;
            XColor black;
            std::memset(&black, 0, sizeof(black));

            Cursor cursor = XCreatePixmapCursor(s.display, srcPix, maskPix, &white, &black, hotspotX, hotspotY);

            XFreePixmap(s.display, srcPix);
            XFreePixmap(s.display, maskPix);

            if (cursor != 0) {
                SelectCursor(s, cursor, std::nullopt);
            }
        }

        void SetSizeLimits(bool hasMin, int minWidth, int minHeight, bool hasMax, int maxWidth, int maxHeight) {
            State &s = S();
            if (s.display == nullptr || s.window == 0) {
                return;
            }
            XSizeHints hints = {};
            hints.flags = 0;
            if (hasMin) {
                hints.flags |= PMinSize;
                hints.min_width = minWidth;
                hints.min_height = minHeight;
            }
            if (hasMax) {
                hints.flags |= PMaxSize;
                hints.max_width = maxWidth;
                hints.max_height = maxHeight;
            }
            XSetWMNormalHints(s.display, s.window, &hints);
        }

        void SetMousePosition(int x, int y) {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                XWarpPointer(s.display, None, s.window, 0, 0, 0, 0, x, y);
                XFlush(s.display);
                s.mousePos = Vec2{static_cast<float>(x), static_cast<float>(y)};
            }
        }

        int GetMonitorWidth() {
            State &s = S();
            if (s.display == nullptr) {
                return 1920;
            }
            return DisplayWidth(s.display, DefaultScreen(s.display));
        }

        int GetMonitorHeight() {
            State &s = S();
            if (s.display == nullptr) {
                return 1080;
            }
            return DisplayHeight(s.display, DefaultScreen(s.display));
        }

        int GetMonitorRefreshRate() {
            State &s = S();
            Display *dpy = s.display ? s.display : XOpenDisplay(nullptr);
            if (!dpy) {
                return 60;
            }
            const bool closeDpy = (dpy != s.display);
            int rate = 60;
            static void *s_xrandrLib = dlopen("libXrandr.so.2", RTLD_LAZY);
            using XRRGetScreenInfoFn = void *(*)(Display *, ::Window);
            using XRRConfigCurrentRateFn = short (*)(void *);
            using XRRFreeScreenConfigInfoFn = void (*)(void *);
            auto getInfo = s_xrandrLib ? reinterpret_cast<XRRGetScreenInfoFn>(dlsym(s_xrandrLib, "XRRGetScreenInfo")) : nullptr;
            auto getRate = s_xrandrLib ? reinterpret_cast<XRRConfigCurrentRateFn>(dlsym(s_xrandrLib, "XRRConfigCurrentRate")) : nullptr;
            auto freeInfo = s_xrandrLib ? reinterpret_cast<XRRFreeScreenConfigInfoFn>(dlsym(s_xrandrLib, "XRRFreeScreenConfigInfo")) : nullptr;
            if (getInfo && getRate && freeInfo) {
                void *cfg = getInfo(dpy, DefaultRootWindow(dpy));
                if (cfg) {
                    const int r = static_cast<int>(getRate(cfg));
                    if (r > 0) {
                        rate = r;
                    }
                    freeInfo(cfg);
                }
            }
            if (closeDpy) {
                XCloseDisplay(dpy);
            }
            return rate;
        }

        void *GetHandle(int type) {
            State &s = S();
            switch (type) {
            case 0:
                return reinterpret_cast<void *>(s.window);
            case 1:
                return reinterpret_cast<void *>(s.display);
            case 2:
                return reinterpret_cast<void *>(s.glxContext);
            case 3:
                return reinterpret_cast<void *>(s.window);
            default:
                return nullptr;
            }
        }

        void *GetProcAddress(const char *name) {
            if (S().display == nullptr || name == nullptr) {
                return nullptr;
            }
            return reinterpret_cast<void *>(glXGetProcAddress(reinterpret_cast<const GLubyte *>(name)));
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
            State &s = S();
            if (s.display != nullptr) {
                unsigned int n = 0;
                XkbGetIndicatorState(s.display, XkbUseCoreKbd, &n);
                return (n & 1) != 0;
            }
            return false;
        }

        bool GetNumLockState() {
            State &s = S();
            if (s.display != nullptr) {
                unsigned int n = 0;
                XkbGetIndicatorState(s.display, XkbUseCoreKbd, &n);
                return (n & 2) != 0;
            }
            return false;
        }

        bool GetScrollLockState() {
            State &s = S();
            if (s.display != nullptr) {
                unsigned int n = 0;
                XkbGetIndicatorState(s.display, XkbUseCoreKbd, &n);
                return (n & 4) != 0;
            }
            return false;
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
                float hwheel = s.mouseHWheel;
                s.mouseHWheel = 0.0f;
                return hwheel;
            }
            float wheel = s.mouseWheel;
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

        void PollGamepads() {
            State &s = S();
            const uint32_t probeTick = s.gamepadProbeCounter++;
            const bool shouldProbe = (probeTick == 0) || ((probeTick % 60) == 0);

            for (std::size_t i = 0; i < s.gamepads.size(); ++i) {
                auto &slot = s.gamepads[i];
                if (slot.fd < 0 && shouldProbe) {
                    const std::string devPath = "/dev/input/js" + std::to_string(i);
                    const int fd = ::open(devPath.c_str(), O_RDONLY | O_NONBLOCK);
                    if (fd >= 0) {
                        slot.fd = fd;
                        slot.available = true;
                        char nameBuf[128] = "Controller";
                        ::ioctl(fd, JSIOCGNAME(sizeof(nameBuf)), nameBuf);
                        slot.name = nameBuf;
                        uint8_t nAxes = 0;
                        uint8_t nBtns = 0;
                        ::ioctl(fd, JSIOCGAXES, &nAxes);
                        ::ioctl(fd, JSIOCGBUTTONS, &nBtns);
                        slot.axisCount = std::min<int>(nAxes, 8);
                        slot.buttonCount = std::min<int>(nBtns, 32);
                        slot.axes.fill(0.0f);
                        slot.buttons.fill(false);
                    }
                }
                if (slot.fd < 0) {
                    continue;
                }
                struct js_event ev{};
                while (::read(slot.fd, &ev, sizeof(ev)) == static_cast<ssize_t>(sizeof(ev))) {
                    const uint8_t type = ev.type & ~JS_EVENT_INIT;
                    if (type == JS_EVENT_BUTTON && ev.number < 32) {
                        const bool down = (ev.value != 0);
                        if (down && !slot.buttons[ev.number] && s.gamepadButtonPressed.size() < 128) {
                            s.gamepadButtonPressed.push(static_cast<int>(ev.number) + 1);
                        }
                        slot.buttons[ev.number] = down;
                    } else if (type == JS_EVENT_AXIS && ev.number < 8) {
                        slot.axes[ev.number] = std::clamp(static_cast<float>(ev.value) / 32767.0f, -1.0f, 1.0f);
                    }
                }
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != 0) {
                    ::close(slot.fd);
                    slot = State::GamepadSlot{};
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
            if (s.display == nullptr || s.window == 0 || s.xdndAware == 0) {
                return;
            }
            if (enabled) {
                Atom version = 5;
                XChangeProperty(s.display, s.window, s.xdndAware, XA_ATOM, 32, PropModeReplace, reinterpret_cast<unsigned char *>(&version), 1);
            } else {
                XDeleteProperty(s.display, s.window, s.xdndAware);
            }
            XFlush(s.display);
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

#endif // defined(__linux__)
