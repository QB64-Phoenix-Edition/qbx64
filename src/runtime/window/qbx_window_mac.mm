#include "qbx_window.hpp"

#if defined(__APPLE__)

// Native macOS Cocoa + NSOpenGL window backend.  Mirrors the X11 backend in
// qbx_window_x11.cpp and is compiled only when __APPLE__ is defined.

#include <Cocoa/Cocoa.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>
#include <dlfcn.h>

#include <array>
#include <queue>
#include <string>

namespace QBX {
namespace Window {

namespace {

constexpr std::size_t MouseButtonCount = 3;

struct State {
  NSWindow *window = nil;
  NSView *view = nil;
  NSOpenGLContext *context = nil;
  int width = 0;
  int height = 0;
  bool shouldClose = false;
  bool hidden = false;
  bool resizable = true;
  bool cursorHidden = false;

  std::bitset<QBX::Window::KeyStateCount> keyDown{};
  std::bitset<QBX::Window::KeyboardButtonCount> keyboardButtons{};
  std::queue<int> keyPressed;
  std::queue<int> charPressed;

  Vec2 mousePos{};
  float mouseWheel = 0.0f;
  float mouseHWheel = 0.0f;
  NSCursor *customCursor = nil;
  std::array<bool, MouseButtonCount> mouseDown{};
  std::queue<int> mousePressed;
  std::queue<int> mouseReleased;
};

State &S() {
  static State s;
  return s;
}

} // namespace

// Forward declarations for the Objective-C event callbacks.
void ProcessKeyEvent(NSEvent *event, bool down);
void ProcessFlagsChanged(NSEvent *event);
void ProcessMouseButton(int button, bool down, NSEvent *event);
void ProcessMouseMove(NSEvent *event);
void ProcessScrollWheel(NSEvent *event);

} // namespace Window
} // namespace QBX

@interface QBXView : NSView
@end

@implementation QBXView

- (BOOL)acceptsFirstResponder {
  return YES;
}

- (void)keyDown:(NSEvent *)event {
  QBX::Window::ProcessKeyEvent(event, true);
}

- (void)keyUp:(NSEvent *)event {
  QBX::Window::ProcessKeyEvent(event, false);
}

- (void)flagsChanged:(NSEvent *)event {
  QBX::Window::ProcessFlagsChanged(event);
}

- (void)mouseDown:(NSEvent *)event {
  QBX::Window::ProcessMouseButton(0, true, event);
}

- (void)mouseUp:(NSEvent *)event {
  QBX::Window::ProcessMouseButton(0, false, event);
}

- (void)rightMouseDown:(NSEvent *)event {
  QBX::Window::ProcessMouseButton(1, true, event);
}

- (void)rightMouseUp:(NSEvent *)event {
  QBX::Window::ProcessMouseButton(1, false, event);
}

- (void)otherMouseDown:(NSEvent *)event {
  if ([event buttonNumber] == 2) {
    QBX::Window::ProcessMouseButton(2, true, event);
  }
}

- (void)otherMouseUp:(NSEvent *)event {
  if ([event buttonNumber] == 2) {
    QBX::Window::ProcessMouseButton(2, false, event);
  }
}

- (void)mouseMoved:(NSEvent *)event {
  QBX::Window::ProcessMouseMove(event);
}

- (void)mouseDragged:(NSEvent *)event {
  QBX::Window::ProcessMouseMove(event);
}

- (void)rightMouseDragged:(NSEvent *)event {
  QBX::Window::ProcessMouseMove(event);
}

- (void)otherMouseDragged:(NSEvent *)event {
  QBX::Window::ProcessMouseMove(event);
}

- (void)scrollWheel:(NSEvent *)event {
  QBX::Window::ProcessScrollWheel(event);
}

@end

@interface QBXWindowDelegate : NSObject <NSWindowDelegate>
@end

@implementation QBXWindowDelegate

- (BOOL)windowShouldClose:(NSWindow *)sender {
  (void)sender;
  QBX::Window::SetShouldClose(true);
  return NO;
}

@end

namespace QBX {
namespace Window {

namespace {

int MapMacKeyCodeToButton0(unsigned short code) {
  switch (code) {
  case 53: return 0x01; // Esc
  case 18: return 0x02; // 1
  case 19: return 0x03; // 2
  case 20: return 0x04; // 3
  case 21: return 0x05; // 4
  case 23: return 0x06; // 5
  case 22: return 0x07; // 6
  case 26: return 0x08; // 7
  case 28: return 0x09; // 8
  case 25: return 0x0A; // 9
  case 29: return 0x0B; // 0
  case 27: return 0x0C; // -
  case 24: return 0x0D; // =
  case 51: return 0x0E; // Backspace
  case 48: return 0x0F; // Tab
  case 12: return 0x10; // Q
  case 13: return 0x11; // W
  case 14: return 0x12; // E
  case 15: return 0x13; // R
  case 17: return 0x14; // T
  case 16: return 0x15; // Y
  case 32: return 0x16; // U
  case 34: return 0x17; // I
  case 31: return 0x18; // O
  case 35: return 0x19; // P
  case 33: return 0x1A; // [
  case 30: return 0x1B; // ]
  case 36: return 0x1C; // Return
  case 59: return 0x1D; // Left Control
  case 0: return 0x1E;  // A
  case 1: return 0x1F;  // S
  case 2: return 0x20;  // D
  case 3: return 0x21;  // F
  case 5: return 0x22;  // G
  case 4: return 0x23;  // H
  case 38: return 0x24; // J
  case 40: return 0x25; // K
  case 37: return 0x26; // L
  case 41: return 0x27; // ;
  case 39: return 0x28; // '
  case 50: return 0x29; // `
  case 56: return 0x2A; // Left Shift
  case 42: return 0x2B; // Backslash
  case 6: return 0x2C;  // Z
  case 7: return 0x2D;  // X
  case 8: return 0x2E;  // C
  case 9: return 0x2F;  // V
  case 11: return 0x30; // B
  case 45: return 0x31; // N
  case 46: return 0x32; // M
  case 43: return 0x33; // ,
  case 47: return 0x34; // .
  case 44: return 0x35; // /
  case 60: return 0x36; // Right Shift
  case 67: return 0x37; // Keypad *
  case 58: return 0x38; // Left Option
  case 49: return 0x39; // Space
  case 57: return 0x3A; // Caps Lock
  case 122: return 0x3B; // F1
  case 120: return 0x3C; // F2
  case 99: return 0x3D;  // F3
  case 118: return 0x3E; // F4
  case 96: return 0x3F;  // F5
  case 97: return 0x40;  // F6
  case 98: return 0x41;  // F7
  case 100: return 0x42; // F8
  case 101: return 0x43; // F9
  case 109: return 0x44; // F10
  case 71: return 0x45;  // Keypad Clear / NumLock
  case 89: return 0x47;  // Keypad 7
  case 91: return 0x48;  // Keypad 8
  case 92: return 0x49;  // Keypad 9
  case 78: return 0x4A;  // Keypad -
  case 86: return 0x4B;  // Keypad 4
  case 87: return 0x4C;  // Keypad 5
  case 88: return 0x4D;  // Keypad 6
  case 69: return 0x4E;  // Keypad +
  case 83: return 0x4F;  // Keypad 1
  case 84: return 0x50;  // Keypad 2
  case 85: return 0x51;  // Keypad 3
  case 82: return 0x52;  // Keypad 0
  case 65: return 0x53;  // Keypad .
  case 103: return 0x57; // F11
  case 111: return 0x58; // F12
  case 76: return 256 + 0x1C;  // Keypad Enter
  case 62: return 256 + 0x1D;  // Right Control
  case 75: return 256 + 0x35;  // Keypad /
  case 61: return 256 + 0x38;  // Right Option
  case 115: return 256 + 0x47; // Home
  case 126: return 256 + 0x48; // Up
  case 116: return 256 + 0x49; // Page Up
  case 123: return 256 + 0x4B; // Left
  case 124: return 256 + 0x4D; // Right
  case 119: return 256 + 0x4F; // End
  case 125: return 256 + 0x50; // Down
  case 121: return 256 + 0x51; // Page Down
  case 114: return 256 + 0x52; // Help / Insert
  case 117: return 256 + 0x53; // Forward Delete
  case 55: return 256 + 0x5B;  // Left Command
  case 54: return 256 + 0x5C;  // Right Command
  default: return -1;
  }
}

void SetKeyboardButton(int button0, bool down) {
  if (button0 >= 0 && static_cast<std::size_t>(button0) < QBX::Window::KeyboardButtonCount) {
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

int MapKeyCode(unsigned short code) {
  switch (code) {
  case 0:
    return 'A';
  case 1:
    return 'S';
  case 2:
    return 'D';
  case 3:
    return 'F';
  case 4:
    return 'H';
  case 5:
    return 'G';
  case 6:
    return 'Z';
  case 7:
    return 'X';
  case 8:
    return 'C';
  case 9:
    return 'V';
  case 11:
    return 'B';
  case 12:
    return 'Q';
  case 13:
    return 'W';
  case 14:
    return 'E';
  case 15:
    return 'R';
  case 16:
    return 'Y';
  case 17:
    return 'T';
  case 18:
    return '1';
  case 19:
    return '2';
  case 20:
    return '3';
  case 21:
    return '4';
  case 22:
    return '6';
  case 23:
    return '5';
  case 24:
    return '=';
  case 25:
    return '9';
  case 26:
    return '7';
  case 27:
    return '-';
  case 28:
    return '8';
  case 29:
    return '0';
  case 30:
    return ']';
  case 31:
    return 'O';
  case 32:
    return 'U';
  case 33:
    return '[';
  case 34:
    return 'I';
  case 35:
    return 'P';
  case 36:
    return 13; // Return
  case 37:
    return 'L';
  case 38:
    return 'J';
  case 39:
    return '\'';
  case 40:
    return 'K';
  case 41:
    return ';';
  case 42:
    return '\\';
  case 43:
    return ',';
  case 44:
    return '/';
  case 45:
    return 'N';
  case 46:
    return 'M';
  case 47:
    return '.';
  case 48:
    return 9; // Tab
  case 49:
    return ' '; // Space
  case 50:
    return '`';
  case 51:
    return 8; // Backspace
  case 53:
    return 27; // Escape
  case 54:
    return 100309; // Right Command
  case 55:
    return 100310; // Left Command
  case 56:
    return 100304; // Left Shift
  case 57:
    return 280; // Caps Lock
  case 58:
    return 100308; // Left Option
  case 59:
    return 100306; // Left Control
  case 60:
    return 100303; // Right Shift
  case 61:
    return 100307; // Right Option
  case 62:
    return 100305; // Right Control
  case 63:
    return 0; // Function (no QBX mapping)
  case 65:
    return 330; // Keypad .
  case 67:
    return 332; // Keypad *
  case 69:
    return 334; // Keypad +
  case 71:
    return 0; // Keypad Clear (no QBX mapping)
  case 75:
    return 331; // Keypad /
  case 76:
    return 13; // Keypad Enter
  case 78:
    return 333; // Keypad -
  case 81:
    return 335; // Keypad =
  case 82:
    return 320; // Keypad 0
  case 83:
    return 321; // Keypad 1
  case 84:
    return 322; // Keypad 2
  case 85:
    return 323; // Keypad 3
  case 86:
    return 324; // Keypad 4
  case 87:
    return 325; // Keypad 5
  case 88:
    return 326; // Keypad 6
  case 89:
    return 327; // Keypad 7
  case 91:
    return 328; // Keypad 8
  case 92:
    return 329; // Keypad 9
  case 96:
    return 16128; // F5
  case 97:
    return 16384; // F6
  case 98:
    return 16640; // F7
  case 99:
    return 15616; // F3
  case 100:
    return 16896; // F8
  case 101:
    return 17152; // F9
  case 103:
    return 34048; // F11
  case 105:
    return 0; // F13 (no QBX mapping)
  case 106:
    return 0; // F16 (no QBX mapping)
  case 107:
    return 0; // F14 (no QBX mapping)
  case 109:
    return 17408; // F10
  case 111:
    return 34304; // F12
  case 113:
    return 0; // F15 (no QBX mapping)
  case 114:
    return 0; // Help (no QBX mapping)
  case 115:
    return 18176; // Home
  case 116:
    return 18688; // Page Up
  case 117:
    return 21248; // Forward Delete
  case 118:
    return 15872; // F4
  case 119:
    return 20224; // End
  case 120:
    return 15360; // F2
  case 121:
    return 20736; // Page Down
  case 122:
    return 15104; // F1
  case 123:
    return 19200; // Left
  case 124:
    return 19712; // Right
  case 125:
    return 20480; // Down
  case 126:
    return 18432; // Up
  default:
    return 0;
  }
}

void SetKeyState(int key, bool down) {
  if (key <= 0 || static_cast<std::size_t>(key) >= QBX::Window::KeyStateCount) {
    return;
  }
  State &s = S();
  s.keyDown.set(static_cast<std::size_t>(key), down);

  switch (key) {
  case 27: s.keyDown.set(256, down); break;
  case 13: s.keyDown.set(257, down); break;
  case 9:  s.keyDown.set(258, down); break;
  case 8:  s.keyDown.set(259, down); break;
  case 19200: s.keyDown.set(263, down); break;
  case 19712: s.keyDown.set(262, down); break;
  case 18432: s.keyDown.set(265, down); break;
  case 20480: s.keyDown.set(264, down); break;
  case 20992: s.keyDown.set(260, down); break;
  case 21248: s.keyDown.set(261, down); break;
  case 18176: s.keyDown.set(268, down); break;
  case 20224: s.keyDown.set(269, down); break;
  case 18688: s.keyDown.set(266, down); break;
  case 20736: s.keyDown.set(267, down); break;
  case 100304: s.keyDown.set(340, down); break;
  case 100303: s.keyDown.set(344, down); break;
  case 100306: s.keyDown.set(341, down); break;
  case 100305: s.keyDown.set(345, down); break;
  case 100308: s.keyDown.set(342, down); break;
  case 100307: s.keyDown.set(346, down); break;
  default:
    if (key >= 'A' && key <= 'Z') {
      s.keyDown.set(static_cast<std::size_t>(key + 32), down);
    } else if (key >= 15104 && key <= 17408 && ((key - 15104) % 256) == 0) {
      int fIndex = (key - 15104) / 256;
      s.keyDown.set(static_cast<std::size_t>(290 + fIndex), down);
    } else if (key == 34048) {
      s.keyDown.set(300, down);
    } else if (key == 34304) {
      s.keyDown.set(301, down);
    }
    break;
  }

  if (down) {
    s.keyPressed.push(key);
  }
}

void UpdateMousePosition(NSEvent *event) {
  State &s = S();
  if (s.window == nil) {
    return;
  }
  NSPoint location = [event locationInWindow];
  NSView *contentView = [s.window contentView];
  NSPoint point = [contentView convertPoint:location fromView:nil];
  NSRect bounds = [contentView bounds];
  s.mousePos.x = static_cast<float>(point.x);
  s.mousePos.y = static_cast<float>(NSHeight(bounds) - point.y);
}

} // namespace

void ProcessKeyEvent(NSEvent *event, bool down) {
  const unsigned short code = [event keyCode];
  SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
  int key = MapKeyCode(code);
  SetKeyState(key, down);

  if (down) {
    NSString *characters = [event characters];
    if ([characters length] > 0) {
      unichar ch = [characters characterAtIndex:0];
      if (ch != 0) {
        S().charPressed.push(static_cast<int>(ch));
      }
    }
  }
}

void ProcessFlagsChanged(NSEvent *event) {
  const unsigned short code = [event keyCode];
  NSEventModifierFlags flags = [event modifierFlags];
  bool down = false;
  switch (code) {
  case 57:
    down = (flags & NSEventModifierFlagCapsLock) != 0;
    SetKeyState(280, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 56:
    down = (flags & NSEventModifierFlagShift) != 0;
    SetKeyState(340, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 60:
    down = (flags & NSEventModifierFlagShift) != 0;
    SetKeyState(344, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 59:
    down = (flags & NSEventModifierFlagControl) != 0;
    SetKeyState(341, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 62:
    down = (flags & NSEventModifierFlagControl) != 0;
    SetKeyState(345, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 58:
    down = (flags & NSEventModifierFlagOption) != 0;
    SetKeyState(342, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 61:
    down = (flags & NSEventModifierFlagOption) != 0;
    SetKeyState(346, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 55:
    down = (flags & NSEventModifierFlagCommand) != 0;
    SetKeyState(343, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  case 54:
    down = (flags & NSEventModifierFlagCommand) != 0;
    SetKeyState(347, down);
    SetKeyboardButton(MapMacKeyCodeToButton0(code), down);
    break;
  default:
    break;
  }
}

void ProcessMouseButton(int button, bool down, NSEvent *event) {
  UpdateMousePosition(event);
  if (button < 0 || static_cast<std::size_t>(button) >= MouseButtonCount) {
    return;
  }
  State &s = S();
  s.mouseDown[static_cast<std::size_t>(button)] = down;
  if (down) {
    s.mousePressed.push(button);
  } else {
    s.mouseReleased.push(button);
  }
}

void ProcessMouseMove(NSEvent *event) { UpdateMousePosition(event); }

void ProcessScrollWheel(NSEvent *event) {
  UpdateMousePosition(event);
  S().mouseWheel += static_cast<float>([event deltaY]);
  S().mouseHWheel += static_cast<float>([event deltaX]);
}

bool Initialize(int width, int height, const std::string &title, bool hidden,
                bool resizable) {
  State &s = S();
  if (s.window != nil) {
    return true;
  }

  @autoreleasepool {
    NSApplicationLoad();
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
    [NSApp finishLaunching];

    // Request the legacy (OpenGL 2.1) profile.  The renderer uses the
    // fixed-function immediate-mode pipeline, which is not available in
    // core profiles on macOS.
    // Try hardware-accelerated first, then software fallbacks so headless/VM
    // runners without GPU acceleration can still create an OpenGL context.
    static constexpr NSOpenGLPixelFormatAttribute kHwAttribs[] = {
        NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersionLegacy,
        NSOpenGLPFAColorSize,     24,
        NSOpenGLPFAAlphaSize,     8,
        NSOpenGLPFADepthSize,     24,
        NSOpenGLPFAStencilSize,   8,
        NSOpenGLPFADoubleBuffer,  NSOpenGLPFAAccelerated,
        NSOpenGLPFAClosestPolicy, 0};

    static constexpr NSOpenGLPixelFormatAttribute kSwFullAttribs[] = {
        NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersionLegacy,
        NSOpenGLPFAColorSize,     24,
        NSOpenGLPFAAlphaSize,     8,
        NSOpenGLPFADepthSize,     24,
        NSOpenGLPFAStencilSize,   8,
        NSOpenGLPFADoubleBuffer,  NSOpenGLPFAClosestPolicy,
        0};

    static constexpr NSOpenGLPixelFormatAttribute kSwDoubleAttribs[] = {
        NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersionLegacy,
        NSOpenGLPFADoubleBuffer,  NSOpenGLPFAClosestPolicy,
        0};

    static constexpr NSOpenGLPixelFormatAttribute kSwMinimalAttribs[] = {
        NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersionLegacy,
        NSOpenGLPFAClosestPolicy, 0};

    const NSOpenGLPixelFormatAttribute *const kCandidates[] = {
        kHwAttribs, kSwFullAttribs, kSwDoubleAttribs, kSwMinimalAttribs};

    NSOpenGLPixelFormat *pixelFormat = nil;
    for (const NSOpenGLPixelFormatAttribute *candidate : kCandidates) {
      pixelFormat = [[NSOpenGLPixelFormat alloc] initWithAttributes:candidate];
      if (pixelFormat != nil) {
        break;
      }
    }

    if (pixelFormat == nil) {
      return false;
    }

    NSUInteger styleMask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                           NSWindowStyleMaskMiniaturizable;
    if (resizable) {
      styleMask |= NSWindowStyleMaskResizable;
    }

    NSRect contentRect = NSMakeRect(0, 0, width, height);
    NSWindow *window =
        [[NSWindow alloc] initWithContentRect:contentRect
                                    styleMask:styleMask
                                      backing:NSBackingStoreBuffered
                                        defer:NO];
    [window setTitle:[NSString stringWithUTF8String:title.c_str()]];
    [window setReleasedWhenClosed:NO];

    // Center the window on the primary screen by default.
    NSScreen *screen = [window screen];
    if (screen == nil) {
      screen = [NSScreen mainScreen];
    }
    if (screen != nil) {
      NSRect screenFrame = [screen frame];
      NSRect windowFrame = [window frame];
      CGFloat x = (screenFrame.size.width - windowFrame.size.width) / 2.0;
      CGFloat y = (screenFrame.size.height - windowFrame.size.height) / 2.0;
      [window setFrameOrigin:NSMakePoint(x, y)];
    }

    NSView *view = [[QBXView alloc] initWithFrame:contentRect];
    [window setContentView:view];

    NSOpenGLContext *context =
        [[NSOpenGLContext alloc] initWithFormat:pixelFormat shareContext:nil];
    [pixelFormat release];
    [context setView:view];
    [context makeCurrentContext];

    QBXWindowDelegate *delegate = [[QBXWindowDelegate alloc] init];
    [window setDelegate:delegate];
    [delegate release];

    [view release];

    s.window = window;
    s.view = view;
    s.context = context;
    s.width = width;
    s.height = height;
    s.resizable = resizable;
    s.hidden = hidden;
    s.shouldClose = false;

    if (!hidden) {
      [window makeKeyAndOrderFront:nil];
      [[NSRunningApplication currentApplication]
          activateWithOptions:NSApplicationActivateAllWindows |
                              NSApplicationActivateIgnoringOtherApps];
    }

    ResetInput();
  }

  return true;
}

bool IsInitialized() { return S().window != nil; }

void Shutdown() {
  State &s = S();
  if (s.window == nil) {
    return;
  }

  [s.window orderOut:nil];
  [s.context clearDrawable];
  [s.context release];
  s.context = nil;

  [s.window release];
  s.window = nil;
  s.view = nil;

  s.shouldClose = false;
  s.hidden = false;
  s.resizable = true;
  s.cursorHidden = false;
  ResetInput();
}

bool IsCloseRequested() { return S().shouldClose; }

bool ShouldClose() { return IsCloseRequested(); }

void SetShouldClose(bool value) { S().shouldClose = value; }

void PollEvents() {
  State &s = S();
  if (s.window == nil) {
    return;
  }

  @autoreleasepool {
    for (;;) {
      NSEvent *event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                          untilDate:[NSDate distantPast]
                                             inMode:NSDefaultRunLoopMode
                                            dequeue:YES];
      if (event == nil) {
        break;
      }
      [NSApp sendEvent:event];
    }
  }
}

void SwapBuffers() {
  State &s = S();
  if (s.context != nil) {
    [s.context flushBuffer];
  }
}

Vec2 Size() {
  State &s = S();
  if (s.window == nil) {
    return {};
  }
  NSView *contentView = [s.window contentView];
  NSRect bounds = [contentView bounds];
  return {static_cast<float>(bounds.size.width),
          static_cast<float>(bounds.size.height)};
}

Vec2 Position() {
  State &s = S();
  if (s.window == nil) {
    return {};
  }
  NSRect frame = [s.window frame];
  NSScreen *screen = [s.window screen];
  if (screen == nil) {
    screen = [NSScreen mainScreen];
  }
  CGFloat screenHeight = [screen frame].size.height;
  return {
      static_cast<float>(frame.origin.x),
      static_cast<float>(screenHeight - (frame.origin.y + frame.size.height))};
}

void SetPosition(int x, int y) {
  State &s = S();
  if (s.window == nil) {
    return;
  }
  NSScreen *screen = [s.window screen];
  if (screen == nil) {
    screen = [NSScreen mainScreen];
  }
  CGFloat screenHeight = [screen frame].size.height;
  [s.window
      setFrameTopLeftPoint:NSMakePoint(static_cast<CGFloat>(x),
                                       screenHeight - static_cast<CGFloat>(y))];
}

void SetSize(int width, int height) {
  State &s = S();
  if (s.window == nil || width <= 0 || height <= 0) {
    return;
  }
  s.width = width;
  s.height = height;
  [s.window setContentSize:NSMakeSize(static_cast<CGFloat>(width),
                                      static_cast<CGFloat>(height))];
}

void SetTitle(const std::string &title) {
  State &s = S();
  if (s.window != nil) {
    [s.window setTitle:[NSString stringWithUTF8String:title.c_str()]];
  }
}

void Show() {
  State &s = S();
  if (s.window != nil) {
    [s.window makeKeyAndOrderFront:nil];
    [s.window deminiaturize:nil];
    [[NSRunningApplication currentApplication]
        activateWithOptions:NSApplicationActivateAllWindows |
                            NSApplicationActivateIgnoringOtherApps];
    s.hidden = false;
  }
}

void Hide() {
  State &s = S();
  if (s.window != nil) {
    [s.window orderOut:nil];
    s.hidden = true;
  }
}

void SetResizable(bool resizable) {
  State &s = S();
  if (s.window != nil) {
    NSUInteger styleMask = [s.window styleMask];
    if (resizable) {
      styleMask |= NSWindowStyleMaskResizable;
    } else {
      styleMask &= ~NSWindowStyleMaskResizable;
    }
    [s.window setStyleMask:styleMask];

    NSView *contentView = [s.window contentView];
    NSSize contentSize = [contentView bounds].size;
    if (resizable) {
      [s.window setContentMinSize:NSMakeSize(1, 1)];
      [s.window setContentMaxSize:NSMakeSize(100000, 100000)];
    } else {
      [s.window setContentMinSize:contentSize];
      [s.window setContentMaxSize:contentSize];
    }
  }
  s.resizable = resizable;
}

bool IsFocused() {
  State &s = S();
  return s.window != nil && [s.window isKeyWindow] == YES;
}

bool IsMinimized() {
  State &s = S();
  return s.window != nil && [s.window isMiniaturized] == YES;
}

static int g_fullscreenMode = 0;
static int g_fullscreenSmooth = 0;

void SetFullscreen(int mode, int smooth) {
  g_fullscreenMode = mode;
  g_fullscreenSmooth = (smooth != 0) ? -1 : 0;
}

int GetFullscreen() { return g_fullscreenMode; }

int GetFullscreenSmooth() { return g_fullscreenSmooth; }

void HideCursor() {
  State &s = S();
  if (!s.cursorHidden) {
    s.cursorHidden = true;
    [NSCursor hide];
  }
}

void ShowCursor() {
  State &s = S();
  if (s.cursorHidden) {
    s.cursorHidden = false;
    [NSCursor unhide];
  }
}

bool IsCursorHidden() { return S().cursorHidden; }

static bool s_macMouseLocked = false;

void SetMouseLock(bool locked) {
  s_macMouseLocked = locked;
  if (locked) {
    HideCursor();
  } else {
    ShowCursor();
  }
}

bool IsMouseLocked() { return s_macMouseLocked; }

void SetCustomCursor(const uint32_t *pixels, int width, int height,
                     int hotspotX, int hotspotY) {
  if (pixels == nullptr || width <= 0 || height <= 0) {
    ResetCustomCursor();
    return;
  }
  @autoreleasepool {
    NSBitmapImageRep *rep =
        [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil
                                                pixelsWide:width
                                                pixelsHigh:height
                                             bitsPerSample:8
                                           samplesPerPixel:4
                                                  hasAlpha:YES
                                                  isPlanar:NO
                                            colorSpaceName:NSDeviceRGBColorSpace
                                              bitmapFormat:0
                                               bytesPerRow:width * 4
                                              bitsPerPixel:32];
    if (rep == nil) {
      return;
    }
    uint8_t *bitmapData = [rep bitmapData];
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        uint32_t p = pixels[y * width + x];
        int offset = (y * width + x) * 4;
        bitmapData[offset + 0] = static_cast<uint8_t>((p >> 16) & 0xFF); // R
        bitmapData[offset + 1] = static_cast<uint8_t>((p >> 8) & 0xFF);  // G
        bitmapData[offset + 2] = static_cast<uint8_t>(p & 0xFF);         // B
        bitmapData[offset + 3] = static_cast<uint8_t>((p >> 24) & 0xFF); // A
      }
    }
    NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize(width, height)];
    [image addRepresentation:rep];
    NSCursor *cursor =
        [[NSCursor alloc] initWithImage:image
                                hotSpot:NSMakePoint(hotspotX, hotspotY)];
    [cursor set];
    S().customCursor = cursor;
  }
}

void ResetCustomCursor() {
  [[NSCursor arrowCursor] set];
  S().customCursor = nil;
}

void SetSizeLimits(bool hasMin, int minWidth, int minHeight, bool hasMax,
                   int maxWidth, int maxHeight) {
  State &s = S();
  if (s.window == nil) {
    return;
  }
  if (hasMin) {
    [s.window setContentMinSize:NSMakeSize(minWidth, minHeight)];
  } else {
    [s.window setContentMinSize:NSMakeSize(0, 0)];
  }
  if (hasMax) {
    [s.window setContentMaxSize:NSMakeSize(maxWidth, maxHeight)];
  } else {
    [s.window setContentMaxSize:NSMakeSize(FLT_MAX, FLT_MAX)];
  }
}

void SetMousePosition(int x, int y) {
  State &s = S();
  if (s.window != nil) {
    NSRect frame = [s.window frame];
    NSRect contentRect = [s.window contentRectForFrameRect:frame];
    CGPoint pt =
        CGPointMake(contentRect.origin.x + x,
                    CGDisplayPixelsHigh(CGMainDisplayID()) -
                        (contentRect.origin.y + contentRect.size.height) + y);
    CGWarpMouseCursorPosition(pt);
    s.mousePos = Vec2{static_cast<float>(x), static_cast<float>(y)};
  }
}

int GetMonitorWidth() {
  State &s = S();
  NSScreen *screen = [s.window screen];
  if (screen == nil) {
    screen = [NSScreen mainScreen];
  }
  if (screen == nil) {
    return 1920;
  }
  return static_cast<int>([screen frame].size.width);
}

int GetMonitorHeight() {
  State &s = S();
  NSScreen *screen = [s.window screen];
  if (screen == nil) {
    screen = [NSScreen mainScreen];
  }
  if (screen == nil) {
    return 1080;
  }
  return static_cast<int>([screen frame].size.height);
}

int GetMonitorRefreshRate() {
  CGDirectDisplayID displayID = CGMainDisplayID();
  State &s = S();
  if (s.window != nil) {
    NSScreen *screen = [s.window screen];
    if (screen != nil) {
      NSDictionary *deviceDescription = [screen deviceDescription];
      NSNumber *screenNumber =
          [deviceDescription objectForKey:@"NSScreenNumber"];
      if (screenNumber != nil) {
        displayID = [screenNumber unsignedIntValue];
      }
    }
  }
  CGDisplayModeRef mode = CGDisplayCopyDisplayMode(displayID);
  if (mode != nullptr) {
    double rate = CGDisplayModeGetRefreshRate(mode);
    CGDisplayModeRelease(mode);
    if (rate > 1.0) {
      return static_cast<int>(rate + 0.5);
    }
  }
  return 60;
}

void *GetHandle(int type) {
  switch (type) {
  case 0:
    return reinterpret_cast<void *>(S().window);
  case 1:
    return reinterpret_cast<void *>(S().view);
  case 2:
    return reinterpret_cast<void *>(S().context);
  default:
    return nullptr;
  }
}

void *GetProcAddress(const char *name) {
  if (name == nullptr) {
    return nullptr;
  }
  return dlsym(RTLD_DEFAULT, name);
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

bool IsKeyPressed(int /*key*/) {
  // The queued key-press API does not retain per-key pressed state.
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
  CGEventFlags flags =
      CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
  return (flags & kCGEventFlagMaskAlphaShift) != 0;
}

bool GetNumLockState() {
  CGEventFlags flags =
      CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
  return (flags & kCGEventFlagMaskNumericPad) != 0;
}

bool GetScrollLockState() { return false; }

Vec2 GetMousePosition() { return S().mousePos; }

float GetMouseWheelMove(int axis) {
  State &s = S();
  if (axis == 1) {
    const float hwheel = s.mouseHWheel;
    s.mouseHWheel = 0.0f;
    return hwheel;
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

bool IsGamepadAvailable(int /*gamepad*/) { return false; }

const char *GetGamepadName(int /*gamepad*/) { return nullptr; }

bool IsGamepadButtonDown(int /*gamepad*/, int /*button*/) { return false; }

float GetGamepadAxisMovement(int /*gamepad*/, int /*axis*/) { return 0.0f; }

int GetGamepadButtonPressed() { return 0; }

void Minimize() {
  State &s = S();
  if (s.window != nil) {
    [s.window miniaturize:nil];
  }
}

void ScreenClick(int x, int y, int button) {
  CGEventType downType = kCGEventLeftMouseDown;
  CGEventType upType = kCGEventLeftMouseUp;
  CGMouseButton cgButton = kCGMouseButtonLeft;
  if (button == 1) {
    downType = kCGEventLeftMouseDown;
    upType = kCGEventLeftMouseUp;
    cgButton = kCGMouseButtonLeft;
  } else if (button == 2) {
    downType = kCGEventRightMouseDown;
    upType = kCGEventRightMouseUp;
    cgButton = kCGMouseButtonRight;
  } else if (button == 3) {
    downType = kCGEventOtherMouseDown;
    upType = kCGEventOtherMouseUp;
    cgButton = kCGMouseButtonCenter;
  }
  CGPoint pos = CGPointMake(x, y);
  CGEventRef down = CGEventCreateMouseEvent(NULL, downType, pos, cgButton);
  if (down) {
    CGEventPost(kCGHIDEventTap, down);
    CFRelease(down);
  }
  CGEventRef up = CGEventCreateMouseEvent(NULL, upType, pos, cgButton);
  if (up) {
    CGEventPost(kCGHIDEventTap, up);
    CFRelease(up);
  }
}

void ScreenMove(int x, int y) {
  State &s = S();
  if (s.window == nil)
    return;
  NSScreen *screen = [s.window screen];
  if (screen == nil) {
    screen = [NSScreen mainScreen];
  }
  if (screen != nil) {
    NSRect screenFrame = [screen frame];
    NSRect windowFrame = [s.window frame];
    CGFloat newY = screenFrame.origin.y + screenFrame.size.height - y -
                   windowFrame.size.height;
    [s.window setFrameOrigin:NSMakePoint(screenFrame.origin.x + x, newY)];
  }
}

void ScreenMoveMiddle() {
  State &s = S();
  if (s.window == nil)
    return;
  NSScreen *screen = [s.window screen];
  if (screen == nil) {
    screen = [NSScreen mainScreen];
  }
  if (screen != nil) {
    NSRect screenFrame = [screen frame];
    NSRect windowFrame = [s.window frame];
    CGFloat x = screenFrame.origin.x +
                (screenFrame.size.width - windowFrame.size.width) / 2.0;
    CGFloat y = screenFrame.origin.y +
                (screenFrame.size.height - windowFrame.size.height) / 2.0;
    [s.window setFrameOrigin:NSMakePoint(x, y)];
  }
}

void ScreenPrint(const QBX::DString &text) {
  if (text.Length() == 0)
    return;
  NSString *nsStr = [[NSString alloc] initWithBytes:text.Data()
                                             length:text.Length()
                                           encoding:NSUTF8StringEncoding];
  if (nsStr == nil)
    return;
  NSUInteger len = [nsStr length];
  unichar *chars = (unichar *)std::malloc(len * sizeof(unichar));
  [nsStr getCharacters:chars range:NSMakeRange(0, len)];

  CGEventRef event = CGEventCreateKeyboardEvent(NULL, 0, true);
  if (event) {
    CGEventKeyboardSetUnicodeString(event, len, chars);
    CGEventPost(kCGHIDEventTap, event);
    CGEventSetType(event, kCGEventKeyUp);
    CGEventPost(kCGHIDEventTap, event);
    CFRelease(event);
  }
  std::free(chars);
}

Image ScreenImage(int x, int y, int width, int height) {
  if (width <= 0 || height <= 0)
    return Image{};

  dispatch_semaphore_t sem = dispatch_semaphore_create(0);
  __block CGImageRef capturedImage = NULL;

  [SCShareableContent getShareableContentWithCompletionHandler:^(
                          SCShareableContent *content, NSError *error) {
    (void)error;
    if (!content || content.displays.count == 0) {
      dispatch_semaphore_signal(sem);
      return;
    }

    SCDisplay *targetDisplay = content.displays.firstObject;
    for (SCDisplay *display in content.displays) {
      if (CGRectContainsPoint(display.frame, CGPointMake(x, y))) {
        targetDisplay = display;
        break;
      }
    }

    SCContentFilter *filter =
        [[SCContentFilter alloc] initWithDisplay:targetDisplay
                           excludingApplications:@[]
                                exceptingWindows:@[]];
    SCStreamConfiguration *config = [[SCStreamConfiguration alloc] init];

    CGRect displayFrame = targetDisplay.frame;
    config.sourceRect = CGRectMake(x - displayFrame.origin.x,
                                   y - displayFrame.origin.y, width, height);
    config.width = width;
    config.height = height;

    [SCScreenshotManager
        captureImageWithFilter:filter
                 configuration:config
             completionHandler:^(CGImageRef sampleBuffer, NSError *capError) {
               (void)capError;
               if (sampleBuffer) {
                 capturedImage = CGImageRetain(sampleBuffer);
               }
               dispatch_semaphore_signal(sem);
             }];
  }];

  dispatch_semaphore_wait(sem, DISPATCH_TIME_FOREVER);

  if (!capturedImage) {
    return Image{};
  }

  size_t w = CGImageGetWidth(capturedImage);
  size_t h = CGImageGetHeight(capturedImage);
  size_t numPixels = w * h;
  void *buffer = std::malloc(numPixels * 4);

  if (!buffer) {
    CGImageRelease(capturedImage);
    return Image{};
  }

  CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
  CGContextRef context = CGBitmapContextCreate(
      buffer, w, h, 8, w * 4, colorSpace,
      static_cast<uint32_t>(kCGImageAlphaPremultipliedLast) |
          static_cast<uint32_t>(kCGBitmapByteOrder32Big));
  CGColorSpaceRelease(colorSpace);

  if (context) {
    CGContextDrawImage(context, CGRectMake(0, 0, w, h), capturedImage);
    CGContextRelease(context);

    uint32_t *p32 = static_cast<uint32_t *>(buffer);
    for (size_t i = 0; i < numPixels; ++i) {
      p32[i] |= 0xFF000000;
    }
  } else {
    std::free(buffer);
    buffer = nullptr;
    w = 0;
    h = 0;
  }

  CGImageRelease(capturedImage);

  if (!buffer)
    return Image{};

  Image img;
  img.width = static_cast<int>(w);
  img.height = static_cast<int>(h);
  img.mipmaps = 1;
  // format defaults to PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
  img.owner = std::shared_ptr<void>(buffer, std::free);
  img.data = buffer;
  return img;
}
} // namespace Window
} // namespace QBX

#endif // defined(__APPLE__)
