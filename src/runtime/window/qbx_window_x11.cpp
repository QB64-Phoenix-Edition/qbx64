#include "qbx_window.hpp"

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

#    include <array>
#    include <cstring>
#    include <queue>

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
                int width = 0;
                int height = 0;
                bool shouldClose = false;
                bool focused = false;
                bool minimized = false;
                bool hidden = false;
                bool resizable = true;
                bool cursorHidden = false;
                Cursor hiddenCursor = 0;
                Cursor defaultCursor = 0;
                Cursor customCursor = 0;

                std::bitset<KeyStateCount> keyDown{};
                std::bitset<KeyboardButtonCount> keyboardButtons{};
                std::queue<int> keyPressed;
                std::queue<int> charPressed;

                Vec2 mousePos{};
                float mouseWheel = 0.0f;
                float mouseHWheel = 0.0f;
                std::array<bool, MouseButtonCount> mouseDown{};
                std::queue<int> mousePressed;
                std::queue<int> mouseReleased;
            };

            State &S() {
                static State s;
                return s;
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
                s.keyboardButtons.reset();
                while (!s.keyPressed.empty()) {
                    s.keyPressed.pop();
                }
                while (!s.charPressed.empty()) {
                    s.charPressed.pop();
                }
                s.mouseDown = {};
                while (!s.mousePressed.empty()) {
                    s.mousePressed.pop();
                }
                while (!s.mouseReleased.empty()) {
                    s.mouseReleased.pop();
                }
                s.mouseWheel = 0.0f;
            }

            void SetKey(int key, bool down) {
                if (key >= 0 && static_cast<std::size_t>(key) < KeyStateCount) {
                    S().keyDown.set(static_cast<std::size_t>(key), down);
                }
            }

            void ProcessKeyEvent(const XKeyEvent &ev, bool down) {
                State &s = S();
                const KeySym rawSym = (ev.display != nullptr) ? XkbKeycodeToKeysym(ev.display, static_cast<KeyCode>(ev.keycode), 0, 0) : 0;
                SetKeyboardButton(MapXKeyEventToButton0(ev, rawSym), down);
                char buffer[32] = {};
                KeySym keysym = 0;
                int len = XLookupString(const_cast<XKeyEvent *>(&ev), buffer, sizeof(buffer) - 1, &keysym, nullptr);

                int key = MapKeysym(keysym);
                if (key > 0) {
                    SetKey(key, down);

                    switch (key) {
                    case 27: SetKey(256, down); break;
                    case 13: SetKey(257, down); break;
                    case 9:  SetKey(258, down); break;
                    case 8:  SetKey(259, down); break;
                    case 19200: SetKey(263, down); break;
                    case 19712: SetKey(262, down); break;
                    case 18432: SetKey(265, down); break;
                    case 20480: SetKey(264, down); break;
                    case 20992: SetKey(260, down); break;
                    case 21248: SetKey(261, down); break;
                    case 18176: SetKey(268, down); break;
                    case 20224: SetKey(269, down); break;
                    case 18688: SetKey(266, down); break;
                    case 20736: SetKey(267, down); break;
                    case 100304: SetKey(340, down); break;
                    case 100303: SetKey(344, down); break;
                    case 100306: SetKey(341, down); break;
                    case 100305: SetKey(345, down); break;
                    case 100308: SetKey(342, down); break;
                    case 100307: SetKey(346, down); break;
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
                        s.mousePressed.push(index);
                    } else {
                        s.mouseReleased.push(index);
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

            s.shouldClose = false;
            s.focused = false;
            s.minimized = false;
            s.hidden = false;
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
                case MotionNotify:
                    s.mousePos.x = static_cast<float>(ev.xmotion.x);
                    s.mousePos.y = static_cast<float>(ev.xmotion.y);
                    break;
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
                    s.minimized = false;
                    s.hidden = true;
                    break;
                case ConfigureNotify:
                    if (ev.xconfigure.width > 0 && ev.xconfigure.height > 0) {
                        s.width = ev.xconfigure.width;
                        s.height = ev.xconfigure.height;
                    }
                    break;
                case ClientMessage:
                    if (static_cast<Atom>(ev.xclient.message_type) == s.wmDelete) {
                        if (static_cast<Atom>(ev.xclient.data.l[0]) == s.wmDelete) {
                            s.shouldClose = true;
                        }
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
            // Not implemented in this slice
        }

        void ScreenClick(int x, int y, int button) {
            // Not implemented in this slice
            (void)x;
            (void)y;
            (void)button;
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
            // Stub for X11
            (void)text;
        }

        Image ScreenImage(int x, int y, int width, int height) {
            (void)x;
            (void)y;
            (void)width;
            (void)height;
            return Image{};
        }

        static int g_fullscreenMode = 0;
        static int g_fullscreenSmooth = 0;

        void SetFullscreen(int mode, int smooth) {
            g_fullscreenMode = mode;
            g_fullscreenSmooth = (smooth != 0) ? -1 : 0;
        }

        int GetFullscreen() {
            return g_fullscreenMode;
        }

        int GetFullscreenSmooth() {
            return g_fullscreenSmooth;
        }

        void HideCursor() {
            State &s = S();
            if (s.display != nullptr && s.window != 0 && s.hiddenCursor != 0) {
                XDefineCursor(s.display, s.window, s.hiddenCursor);
                s.cursorHidden = true;
            }
        }

        void ShowCursor() {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                XUndefineCursor(s.display, s.window);
                s.cursorHidden = false;
            }
        }

        bool IsCursorHidden() {
            return S().cursorHidden;
        }

        static bool s_x11MouseLocked = false;

        void SetMouseLock(bool locked) {
            s_x11MouseLocked = locked;
            State &s = S();
            if (locked) {
                HideCursor();
                if (s.display != nullptr && s.window != 0) {
                    XGrabPointer(s.display, s.window, True, PointerMotionMask | ButtonPressMask | ButtonReleaseMask, GrabModeAsync, GrabModeAsync, s.window,
                                 s.hiddenCursor, CurrentTime);
                }
            } else {
                if (s.display != nullptr) {
                    XUngrabPointer(s.display, CurrentTime);
                }
                ShowCursor();
            }
        }

        bool IsMouseLocked() {
            return s_x11MouseLocked;
        }

        void SetCustomCursor(const uint32_t *pixels, int width, int height, int hotspotX, int hotspotY) {
            State &s = S();
            if (s.display == nullptr || s.window == 0 || pixels == nullptr || width <= 0 || height <= 0) {
                ResetCustomCursor();
                return;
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

            if (s.customCursor != 0) {
                XFreeCursor(s.display, s.customCursor);
            }
            s.customCursor = cursor;
            XDefineCursor(s.display, s.window, s.customCursor);
        }

        void ResetCustomCursor() {
            State &s = S();
            if (s.display != nullptr && s.window != 0) {
                if (s.customCursor != 0) {
                    XUndefineCursor(s.display, s.window);
                    XFreeCursor(s.display, s.customCursor);
                    s.customCursor = 0;
                }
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
            return 60;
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
            // The queued key-press API does not retain per-key pressed state.
            (void)key;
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
            // Simple press-edge detection by looking at the front of the queue.
            if (!s.mousePressed.empty() && s.mousePressed.front() == button) {
                s.mousePressed.pop();
                return true;
            }
            return false;
        }

        bool IsMouseButtonReleased(int button) {
            if (button < 0 || static_cast<std::size_t>(button) >= MouseButtonCount) {
                return false;
            }
            State &s = S();
            if (!s.mouseReleased.empty() && s.mouseReleased.front() == button) {
                s.mouseReleased.pop();
                return true;
            }
            return false;
        }

        bool IsGamepadAvailable(int /*gamepad*/) {
            return false;
        }

        const char *GetGamepadName(int /*gamepad*/) {
            return nullptr;
        }

        bool IsGamepadButtonDown(int /*gamepad*/, int /*button*/) {
            return false;
        }

        float GetGamepadAxisMovement(int /*gamepad*/, int /*axis*/) {
            return 0.0f;
        }

        int GetGamepadButtonPressed() {
            return 0;
        }

    } // namespace Window
} // namespace QBX

#endif // defined(__linux__)
