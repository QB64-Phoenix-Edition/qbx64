#include "qbx_window.hpp"
#include "system/qbx_mainloop.hpp"
#include "qbx_window_common.hpp"

#if defined(__APPLE__)

// Native macOS Cocoa + NSOpenGL window backend.  Mirrors the X11 backend in
// qbx_window_x11.cpp and is compiled only when __APPLE__ is defined.

#include <Cocoa/Cocoa.h>
#include <IOKit/hid/IOHIDManager.h>
#import <ScreenCaptureKit/ScreenCaptureKit.h>
#include <dlfcn.h>

#include <algorithm>
#include <array>
#include <deque>
#include <mutex>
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
  bool mouseLocked = false;

  std::bitset<QBX::Window::KeyStateCount> keyDown{};
  std::bitset<QBX::Window::KeyStateCount> keyPressedEdges{};
  std::bitset<QBX::Window::KeyboardButtonCount> keyboardButtons{};
  std::queue<int> keyPressed;
  std::queue<int> charPressed;

  Vec2 mousePos{};
  float mouseDeltaX = 0.0f;
  float mouseDeltaY = 0.0f;
  float mouseWheel = 0.0f;
  float mouseHWheel = 0.0f;
  NSCursor *cursor = nil;
  std::array<bool, MouseButtonCount> mouseDown{};
  std::deque<int> mousePressed;
  std::deque<int> mouseReleased;

  struct GamepadAxis {
    IOHIDElementRef element = nullptr;
    CFIndex minVal = 0;
    CFIndex maxVal = 255;
  };
  struct GamepadSlot {
    IOHIDDeviceRef device = nullptr;
    bool available = false;
    std::string name;
    int axisCount = 0;
    int buttonCount = 0;
    std::array<GamepadAxis, 8> axisElems{};
    std::array<IOHIDElementRef, 32> buttonElems{};
    std::array<float, 8> axes{};
    std::array<bool, 32> buttons{};
  };
  IOHIDManagerRef hidManager = nullptr;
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

NSCursor *SelectedCursor() {
  NSCursor *cursor = S().cursor;
  return cursor != nil ? cursor : [NSCursor arrowCursor];
}

void UpdateClientCursor(const State &s) {
  if (!s.cursorHidden && [s.window isKeyWindow]) {
    const NSPoint point =
        [s.view convertPoint:[s.window mouseLocationOutsideOfEventStream]
                    fromView:nil];
    if (NSMouseInRect(point, [s.view visibleRect], [s.view isFlipped])) {
      [SelectedCursor() set];
    }
  }
}

void SelectCursor(NSCursor *cursor) {
  State &s = S();
  [cursor retain];
  [s.cursor release];
  s.cursor = cursor;
  [s.window invalidateCursorRectsForView:s.view];
  UpdateClientCursor(s);
}

} // namespace

// Forward declarations for the Objective-C event callbacks.
void ProcessKeyEvent(NSEvent *event, bool down);
void ProcessFlagsChanged(NSEvent *event);
void ProcessMouseButton(int button, bool down, NSEvent *event);
void ProcessMouseMove(NSEvent *event);
void ProcessScrollWheel(NSEvent *event);
void ProcessDroppedFiles(NSArray<NSURL *> *urls);

} // namespace Window
} // namespace QBX

@interface QBXView : NSView <NSDraggingDestination>
@end

@implementation QBXView

- (BOOL)acceptsFirstResponder {
  return YES;
}

- (void)resetCursorRects {
  [super resetCursorRects];
  [self addCursorRect:[self visibleRect] cursor:QBX::Window::SelectedCursor()];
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

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender {
  (void)sender;
  return NSDragOperationCopy;
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
  NSPasteboard *pb = [sender draggingPasteboard];
  NSArray<NSURL *> *urls =
      [pb readObjectsForClasses:@[ [NSURL class] ]
                        options:@{NSPasteboardURLReadingFileURLsOnlyKey : @YES}];
  if (urls != nil && [urls count] > 0) {
    QBX::Window::ProcessDroppedFiles(urls);
    return YES;
  }
  return NO;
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
  s.mousePressed.clear();
  s.mouseReleased.clear();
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
  if (down && !s.keyDown.test(static_cast<std::size_t>(key))) {
    s.keyPressedEdges.set(static_cast<std::size_t>(key));
  }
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
  if (down && ![event isARepeat] &&
      ([event modifierFlags] & NSEventModifierFlagOption) != 0 &&
      (code == 36 || code == 76)) {
    if (Internal::TryCycleFullscreen()) {
      return;
    }
  }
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
    s.mousePressed.push_back(button);
  } else {
    s.mouseReleased.push_back(button);
  }
}

void ProcessMouseMove(NSEvent *event) {
  UpdateMousePosition(event);
  State &s = S();
  s.mouseDeltaX += static_cast<float>([event deltaX]);
  s.mouseDeltaY += static_cast<float>([event deltaY]);
}

void ProcessScrollWheel(NSEvent *event) {
  UpdateMousePosition(event);
  S().mouseWheel += static_cast<float>([event deltaY]);
  S().mouseHWheel += static_cast<float>([event deltaX]);
}

void ProcessDroppedFiles(NSArray<NSURL *> *urls) {
  if (urls == nil) {
    return;
  }
  State &s = S();
  std::lock_guard<std::mutex> lock(s.dropMtx);
  for (NSURL *url in urls) {
    if ([url isFileURL]) {
      const char *fsPath = [url fileSystemRepresentation];
      if (fsPath != nullptr && fsPath[0] != '\0') {
        s.droppedFiles.emplace_back(fsPath);
      }
    }
  }
}

bool Initialize(int width, int height, const std::string &title, bool hidden,
                bool resizable) {
  return QBX::MainLoop::RunOnMainThread([&]() -> bool {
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
    [window setAcceptsMouseMovedEvents:YES];
    [window setCollectionBehavior:NSWindowCollectionBehaviorFullScreenPrimary];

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
    if (s.hidManager != nullptr) {
    IOHIDManagerClose(s.hidManager, kIOHIDOptionsTypeNone);
    CFRelease(s.hidManager);
    s.hidManager = nullptr;
  }
  for (auto &slot : s.gamepads) {
    slot = State::GamepadSlot{};
  }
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
  });
}

bool IsInitialized() { return S().window != nil; }

void Shutdown() {
  QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    if (s.window == nil) {
      return;
    }

    [s.window orderOut:nil];
    SetMouseLock(false);
    ShowCursor();
    [s.context clearDrawable];
    [s.context release];
    s.context = nil;

    [s.window release];
    s.window = nil;
    s.view = nil;
    [s.cursor release];
    s.cursor = nil;

    if (s.hidManager != nullptr) {
      IOHIDManagerClose(s.hidManager, kIOHIDOptionsTypeNone);
      CFRelease(s.hidManager);
      s.hidManager = nullptr;
    }
    for (auto &slot : s.gamepads) {
      slot = State::GamepadSlot{};
    }
    s.shouldClose = false;
    s.hidden = false;
    s.resizable = true;
    s.cursorHidden = false;
    ResetInput();
  });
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
  PollGamepads();
}

void SwapBuffers() {
  State &s = S();
  if (s.context != nil) {
    [s.context flushBuffer];
  }
}

Vec2 Size() {
  return QBX::MainLoop::RunOnMainThread([]() -> Vec2 {
    State &s = S();
    if (s.window == nil) {
      return {};
    }
    NSView *contentView = [s.window contentView];
    NSRect bounds = [contentView bounds];
    return {static_cast<float>(bounds.size.width),
            static_cast<float>(bounds.size.height)};
  });
}

Vec2 Position() {
  return QBX::MainLoop::RunOnMainThread([]() -> Vec2 {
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
  });
}

void SetPosition(int x, int y) {
  QBX::MainLoop::RunOnMainThread([x, y]() {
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
  });
}

void SetSize(int width, int height) {
  QBX::MainLoop::RunOnMainThread([width, height]() {
    State &s = S();
    if (s.window == nil || width <= 0 || height <= 0) {
      return;
    }
    s.width = width;
    s.height = height;
    [s.window setContentSize:NSMakeSize(static_cast<CGFloat>(width),
                                        static_cast<CGFloat>(height))];
  });
}

void SetTitle(const std::string &title) {
  QBX::MainLoop::RunOnMainThread([&]() {
    State &s = S();
    if (s.window != nil) {
      [s.window setTitle:[NSString stringWithUTF8String:title.c_str()]];
    }
  });
}

void Show() {
  QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    if (s.window != nil) {
      [s.window makeKeyAndOrderFront:nil];
      [s.window deminiaturize:nil];
      [[NSRunningApplication currentApplication]
          activateWithOptions:NSApplicationActivateAllWindows |
                              NSApplicationActivateIgnoringOtherApps];
      s.hidden = false;
    }
  });
}

void Hide() {
  QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    if (s.window != nil) {
      [s.window orderOut:nil];
      s.hidden = true;
    }
  });
}

void SetResizable(bool resizable) {
  QBX::MainLoop::RunOnMainThread([resizable]() {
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
  });
}

bool IsFocused() {
  return QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    return s.window != nil && [s.window isKeyWindow] == YES;
  });
}

bool IsMinimized() {
  return QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    return s.window != nil && [s.window isMiniaturized] == YES;
  });
}

void SetFullscreen(int mode, int smooth) {
  QBX::MainLoop::RunOnMainThread([mode, smooth]() {
    State &s = S();
    const int sanitizedMode = (mode == 1 || mode == 2) ? mode : 0;
    const int sanitizedSmooth = (sanitizedMode != 0 && smooth != 0) ? -1 : 0;

    if (s.window != nil) {
      const bool currentlyFull =
          ([s.window styleMask] & NSWindowStyleMaskFullScreen) != 0;
      if ((sanitizedMode != 0) != currentlyFull) {
        [s.window toggleFullScreen:nil];
      }
      NSView *contentView = [s.window contentView];
      if (contentView != nil) {
        NSSize contentSize = [contentView bounds].size;
        s.width = static_cast<int>(contentSize.width);
        s.height = static_cast<int>(contentSize.height);
      }
    }

    Internal::RecordFullscreenState(sanitizedMode, sanitizedSmooth);
  });
}

static NSImage *CreateNSImageFromBgra(const uint32_t *pixels, int width,
                                      int height) {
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
    return nil;
  }
  uint8_t *bitmapData = [rep bitmapData];
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      const uint32_t p = pixels[y * width + x];
      const int offset = (y * width + x) * 4;
      bitmapData[offset + 0] = static_cast<uint8_t>((p >> 16) & 0xFF);
      bitmapData[offset + 1] = static_cast<uint8_t>((p >> 8) & 0xFF);
      bitmapData[offset + 2] = static_cast<uint8_t>(p & 0xFF);
      bitmapData[offset + 3] = static_cast<uint8_t>((p >> 24) & 0xFF);
    }
  }
  NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize(width, height)];
  [image addRepresentation:rep];
  [rep release];
  return image;
}

void SetIcon(const uint32_t *pixels, int width, int height,
             const uint32_t *smallPixels, int smallWidth, int smallHeight) {
  QBX::MainLoop::RunOnMainThread([&]() {
    (void)smallPixels;
    (void)smallWidth;
    (void)smallHeight;
    if (pixels == nullptr || width <= 0 || height <= 0) {
      ResetIcon();
      return;
    }
    @autoreleasepool {
      NSImage *image = CreateNSImageFromBgra(pixels, width, height);
      if (image != nil) {
        [NSApp setApplicationIconImage:image];
        [image release];
      }
    }
  });
}

void SetAcceptFileDrop(bool enabled) {
  QBX::MainLoop::RunOnMainThread([enabled]() {
    State &s = S();
    if (s.view == nil) {
      return;
    }
    @autoreleasepool {
      if (enabled) {
        [s.view registerForDraggedTypes:@[ NSPasteboardTypeFileURL ]];
      } else {
        [s.view unregisterDraggedTypes];
      }
    }
  });
}

std::vector<std::string> TakeDroppedFiles() {
  State &s = S();
  std::lock_guard<std::mutex> lock(s.dropMtx);
  std::vector<std::string> out = std::move(s.droppedFiles);
  s.droppedFiles.clear();
  return out;
}

void ResetIcon() {
  QBX::MainLoop::RunOnMainThread([]() {
    @autoreleasepool {
      [NSApp setApplicationIconImage:nil];
    }
  });
}

void HideCursor() {
  QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    if (!s.cursorHidden) {
      s.cursorHidden = true;
      [NSCursor hide];
    }
  });
}

void ShowCursor() {
  QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    if (s.cursorHidden) {
      s.cursorHidden = false;
      [NSCursor unhide];
    }
    UpdateClientCursor(s);
  });
}

bool IsCursorHidden() { return S().cursorHidden; }

void SetMouseLock(bool locked) {
  QBX::MainLoop::RunOnMainThread([locked]() {
    State &s = S();
    if (s.mouseLocked == locked) {
      return;
    }
    s.mouseLocked = locked;
    CGAssociateMouseAndMouseCursorPosition(locked ? FALSE : TRUE);
  });
}

bool IsMouseLocked() { return S().mouseLocked; }

void SetStandardCursor(StandardCursor style) {
  QBX::MainLoop::RunOnMainThread([style]() {
    @autoreleasepool {
      NSCursor *cursor = [NSCursor arrowCursor];
      switch (style) {
      case StandardCursor::PointingHand:
        cursor = [NSCursor pointingHandCursor];
        break;
      case StandardCursor::Text:
        cursor = [NSCursor IBeamCursor];
        break;
      case StandardCursor::Crosshair:
        cursor = [NSCursor crosshairCursor];
        break;
      case StandardCursor::ResizeVertical:
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 150000
        if (@available(macOS 15.0, *)) {
          cursor = [NSCursor rowResizeCursor];
          break;
        }
#endif
        cursor = [NSCursor resizeUpDownCursor];
        break;
      case StandardCursor::ResizeHorizontal:
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 150000
        if (@available(macOS 15.0, *)) {
          cursor = [NSCursor columnResizeCursor];
          break;
        }
#endif
        cursor = [NSCursor resizeLeftRightCursor];
        break;
      case StandardCursor::ResizeNWSE:
      case StandardCursor::ResizeNESW:
#if __MAC_OS_X_VERSION_MAX_ALLOWED >= 150000
        if (@available(macOS 15.0, *)) {
          const auto corner = style == StandardCursor::ResizeNWSE
                                  ? NSCursorFrameResizePositionTopLeft
                                  : NSCursorFrameResizePositionTopRight;
          cursor = [NSCursor
              frameResizeCursorFromPosition:corner
                               inDirections:NSCursorFrameResizeDirectionsAll];
        }
#endif
        break;
      case StandardCursor::Move:
        cursor = [NSCursor openHandCursor];
        break;
      case StandardCursor::NotAllowed:
        cursor = [NSCursor operationNotAllowedCursor];
        break;
      case StandardCursor::Arrow:
      case StandardCursor::Wait:
      case StandardCursor::Help:
      case StandardCursor::Cycle:
        break;
      }
      SelectCursor(cursor);
    }
  });
}

void SetCustomCursor(const uint32_t *pixels, int width, int height,
                     int hotspotX, int hotspotY) {
  QBX::MainLoop::RunOnMainThread([&]() {
    if (pixels == nullptr || width <= 0 || height <= 0) {
      SetStandardCursor(StandardCursor::Arrow);
      return;
    }
    @autoreleasepool {
      NSImage *image = CreateNSImageFromBgra(pixels, width, height);
      if (image == nil) {
        return;
      }
      NSCursor *cursor = [[NSCursor alloc]
          initWithImage:image
                hotSpot:NSMakePoint(std::clamp(hotspotX, 0, width - 1),
                                    std::clamp(hotspotY, 0, height - 1))];
      [image release];
      if (cursor != nil) {
        SelectCursor(cursor);
        [cursor release];
      }
    }
  });
}

void SetSizeLimits(bool hasMin, int minWidth, int minHeight, bool hasMax,
                   int maxWidth, int maxHeight) {
  QBX::MainLoop::RunOnMainThread([&]() {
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
  });
}

void SetMousePosition(int x, int y) {
  QBX::MainLoop::RunOnMainThread([x, y]() {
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
  });
}

int GetMonitorWidth() {
  return QBX::MainLoop::RunOnMainThread([]() -> int {
    State &s = S();
    NSScreen *screen = [s.window screen];
    if (screen == nil) {
      screen = [NSScreen mainScreen];
    }
    if (screen == nil) {
      return 1920;
    }
    return static_cast<int>([screen frame].size.width);
  });
}

int GetMonitorHeight() {
  return QBX::MainLoop::RunOnMainThread([]() -> int {
    State &s = S();
    NSScreen *screen = [s.window screen];
    if (screen == nil) {
      screen = [NSScreen mainScreen];
    }
    if (screen == nil) {
      return 1080;
    }
    return static_cast<int>([screen frame].size.height);
  });
}

int GetMonitorRefreshRate() {
  return QBX::MainLoop::RunOnMainThread([]() -> int {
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
  });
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
  CGEventFlags flags =
      CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
  return (flags & kCGEventFlagMaskAlphaShift) != 0;
}

bool GetNumLockState() {
  CGEventFlags flags =
      CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
  return (flags & kCGEventFlagMaskNumericPad) != 0;
}

bool GetScrollLockState() {
  if (CGEventSourceKeyState(kCGEventSourceStateHIDSystemState, 0x6B)) {
    return true;
  }
  IOHIDManagerRef mgr =
      IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
  if (!mgr) {
    return false;
  }
  NSDictionary *matching = @{
    @kIOHIDDeviceUsagePageKey : @(kHIDPage_GenericDesktop),
    @kIOHIDDeviceUsageKey : @(kHIDUsage_GD_Keyboard)
  };
  IOHIDManagerSetDeviceMatching(mgr, (__bridge CFDictionaryRef)matching);
  if (IOHIDManagerOpen(mgr, kIOHIDOptionsTypeNone) != kIOReturnSuccess) {
    CFRelease(mgr);
    return false;
  }
  bool active = false;
  CFSetRef devs = IOHIDManagerCopyDevices(mgr);
  if (devs) {
    CFIndex n = CFSetGetCount(devs);
    if (n > 0) {
      std::vector<const void *> vals(static_cast<std::size_t>(n));
      CFSetGetValues(devs, vals.data());
      for (CFIndex i = 0; i < n && !active; ++i) {
        auto dev = static_cast<IOHIDDeviceRef>(const_cast<void *>(vals[i]));
        CFArrayRef elems = IOHIDDeviceCopyMatchingElements(dev, NULL, kIOHIDOptionsTypeNone);
        if (elems) {
          CFIndex ec = CFArrayGetCount(elems);
          for (CFIndex j = 0; j < ec; ++j) {
            auto el = static_cast<IOHIDElementRef>(const_cast<void *>(CFArrayGetValueAtIndex(elems, j)));
            if (IOHIDElementGetUsagePage(el) == kHIDPage_LEDs &&
                IOHIDElementGetUsage(el) == kHIDUsage_LED_ScrollLock) {
              IOHIDValueRef val = nullptr;
              if (IOHIDDeviceGetValue(dev, el, &val) == kIOReturnSuccess && val) {
                if (IOHIDValueGetIntegerValue(val) != 0) {
                  active = true;
                  break;
                }
              }
            }
          }
          CFRelease(elems);
        }
      }
    }
    CFRelease(devs);
  }
  IOHIDManagerClose(mgr, kIOHIDOptionsTypeNone);
  CFRelease(mgr);
  return active;
}

Vec2 GetMousePosition() { return S().mousePos; }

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
  if (s.hidManager == nullptr) {
    s.hidManager =
        IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
    if (s.hidManager != nullptr) {
      int pages[] = {kHIDPage_GenericDesktop};
      int usages[] = {kHIDUsage_GD_Joystick, kHIDUsage_GD_GamePad,
                      kHIDUsage_GD_MultiAxisController};
      CFMutableArrayRef criteria =
          CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
      for (int u : usages) {
        CFMutableDictionaryRef dict = CFDictionaryCreateMutable(
            kCFAllocatorDefault, 0, &kCFTypeDictionaryKeyCallBacks,
            &kCFTypeDictionaryValueCallBacks);
        CFNumberRef pageNum =
            CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &pages[0]);
        CFNumberRef usageNum =
            CFNumberCreate(kCFAllocatorDefault, kCFNumberIntType, &u);
        CFDictionarySetValue(dict, CFSTR(kIOHIDDeviceUsagePageKey), pageNum);
        CFDictionarySetValue(dict, CFSTR(kIOHIDDeviceUsageKey), usageNum);
        CFArrayAppendValue(criteria, dict);
        CFRelease(pageNum);
        CFRelease(usageNum);
        CFRelease(dict);
      }
      IOHIDManagerSetDeviceMatchingMultiple(s.hidManager, criteria);
      CFRelease(criteria);
      IOHIDManagerOpen(s.hidManager, kIOHIDOptionsTypeNone);
    }
  }
  if (s.hidManager == nullptr) {
    return;
  }

  const uint32_t probeTick = s.gamepadProbeCounter++;
  if (probeTick == 0 || (probeTick % 60) == 0) {
    CFSetRef devSet = IOHIDManagerCopyDevices(s.hidManager);
    for (auto &slot : s.gamepads) {
      slot.available = false;
      slot.axisCount = 0;
      slot.buttonCount = 0;
    }
    if (devSet != nullptr) {
      CFIndex count = CFSetGetCount(devSet);
      std::vector<const void *> vals(static_cast<std::size_t>(count));
      CFSetGetValues(devSet, vals.data());
      std::size_t slotIdx = 0;
      for (CFIndex i = 0; i < count && slotIdx < s.gamepads.size(); ++i) {
        IOHIDDeviceRef dev =
            static_cast<IOHIDDeviceRef>(const_cast<void *>(vals[i]));
        auto &slot = s.gamepads[slotIdx];
        slot.device = dev;
        slot.available = true;
        slot.name = "Controller " + std::to_string(slotIdx + 1);
        CFTypeRef prod = IOHIDDeviceGetProperty(dev, CFSTR(kIOHIDProductKey));
        if (prod != nullptr && CFGetTypeID(prod) == CFStringGetTypeID()) {
          char buf[128] = {};
          if (CFStringGetCString(static_cast<CFStringRef>(prod), buf,
                                 sizeof(buf), kCFStringEncodingUTF8)) {
            slot.name = buf;
          }
        }
        CFArrayRef elems = IOHIDDeviceCopyMatchingElements(
            dev, nullptr, kIOHIDOptionsTypeNone);
        if (elems != nullptr) {
          CFIndex ec = CFArrayGetCount(elems);
          for (CFIndex ei = 0; ei < ec; ++ei) {
            IOHIDElementRef elem = static_cast<IOHIDElementRef>(
                const_cast<void *>(CFArrayGetValueAtIndex(elems, ei)));
            const uint32_t up = IOHIDElementGetUsagePage(elem);
            const uint32_t u = IOHIDElementGetUsage(elem);
            if (up == kHIDPage_Button && u >= 1 && slot.buttonCount < 32) {
              slot.buttonElems[static_cast<std::size_t>(slot.buttonCount++)] =
                  elem;
            } else if (up == kHIDPage_GenericDesktop && u >= kHIDUsage_GD_X &&
                       u <= kHIDUsage_GD_Rz && slot.axisCount < 8) {
              auto &ax = slot.axisElems[static_cast<std::size_t>(slot.axisCount++)];
              ax.element = elem;
              ax.minVal = IOHIDElementGetLogicalMin(elem);
              ax.maxVal = IOHIDElementGetLogicalMax(elem);
            }
          }
          CFRelease(elems);
        }
        ++slotIdx;
      }
      CFRelease(devSet);
    }
  }

  for (auto &slot : s.gamepads) {
    if (!slot.available || slot.device == nullptr) {
      continue;
    }
    for (int a = 0; a < slot.axisCount; ++a) {
      IOHIDValueRef val = nullptr;
      if (IOHIDDeviceGetValue(slot.device, slot.axisElems[a].element, &val) ==
              kIOReturnSuccess &&
          val != nullptr) {
        const CFIndex raw = IOHIDValueGetIntegerValue(val);
        const CFIndex minV = slot.axisElems[a].minVal;
        const CFIndex maxV = slot.axisElems[a].maxVal;
        if (maxV > minV) {
          const float n = (static_cast<float>(raw - minV) /
                           static_cast<float>(maxV - minV)) *
                              2.0f -
                          1.0f;
          slot.axes[a] = std::clamp(n, -1.0f, 1.0f);
        }
      }
    }
    for (int b = 0; b < slot.buttonCount; ++b) {
      IOHIDValueRef val = nullptr;
      if (IOHIDDeviceGetValue(slot.device, slot.buttonElems[b], &val) ==
              kIOReturnSuccess &&
          val != nullptr) {
        const bool down = (IOHIDValueGetIntegerValue(val) != 0);
        if (down && !slot.buttons[b] && s.gamepadButtonPressed.size() < 128) {
          s.gamepadButtonPressed.push(b + 1);
        }
        slot.buttons[b] = down;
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

void Minimize() {
  QBX::MainLoop::RunOnMainThread([]() {
    State &s = S();
    if (s.window != nil) {
      [s.window miniaturize:nil];
    }
  });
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
  QBX::MainLoop::RunOnMainThread([x, y]() {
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
  });
}

void ScreenMoveMiddle() {
  QBX::MainLoop::RunOnMainThread([]() {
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
  });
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
  [nsStr release];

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
    [filter release];
    [config release];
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
      static_cast<uint32_t>(kCGImageAlphaPremultipliedFirst) |
          static_cast<uint32_t>(kCGBitmapByteOrder32Little));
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
