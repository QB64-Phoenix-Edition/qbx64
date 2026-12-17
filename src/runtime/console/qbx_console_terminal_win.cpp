// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#ifdef _WIN32

#    include "qbx_console.hpp"
#    include "graphics/qbx_graphics.hpp"

#    ifndef _WIN32_WINNT
#        define _WIN32_WINNT 0x0600
#    endif
#    ifndef NOMINMAX
#        define NOMINMAX
#    endif
#    include <windows.h>

#    include <algorithm>
#    include <cstdio>
#    include <cstdlib>
#    include <io.h>
#    include <iostream>
#    include <string>

namespace QBX {

    struct ConsoleTerminalData {
        int64_t cols = 80;
        int64_t rows = 25;
        bool isTtyIn = false;
        bool isTtyOut = false;
        bool visible = true;
        bool cursorVisible = true;
        uint8_t cursorSize = 25;
        uint8_t fg = 7;
        uint8_t bg = 0;
        bool blinkEnabled = true;
        bool controlChrOff = false;
    };

    void Console::Initialize(int32_t mode) {
        if (s_terminal != nullptr) {
            Shutdown();
        }

        s_mode = static_cast<Mode>(mode);
        if (s_mode == Mode::None) {
            return;
        }

        static bool atexitRegistered = false;
        if (!atexitRegistered) {
            atexitRegistered = true;
            std::atexit(&Console::Shutdown);
        }

        s_terminal = new ConsoleTerminalData;
        s_terminal->isTtyIn = _isatty(_fileno(stdin)) != 0;
        s_terminal->isTtyOut = _isatty(_fileno(stdout)) != 0;
        s_terminal->visible = true;
        s_terminal->cursorVisible = true;
        s_terminal->cursorSize = 25;

        if (s_terminal->isTtyOut) {
            HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD mode = 0;
            if (GetConsoleMode(hOut, &mode)) {
                SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            }
        }

        // Create the dummy console image surface that _CONSOLE and _DEST _CONSOLE
        // will refer to.
        const int64_t consoleHandle = Graphics::InitializeConsoleImage();
        if (IsConsoleOnly()) {
            Graphics::Dest(consoleHandle);
            Graphics::Source(consoleHandle);
        } else {
            Graphics::Dest(0);
            Graphics::Source(0);
        }
    }

    void Console::Shutdown() {
        if (s_terminal == nullptr) {
            return;
        }

        if (s_terminal->isTtyOut) {
            std::fputs("\033[0m\033[?25h", stdout);
            std::fflush(stdout);
        }

        delete s_terminal;
        s_terminal = nullptr;
        s_mode = Mode::None;
    }

    Console::Mode Console::GetMode() {
        return s_mode;
    }

    bool Console::IsActive() {
        return s_mode != Mode::None;
    }

    bool Console::IsConsoleOnly() {
        return s_mode == Mode::ConsoleOnly;
    }

    bool Console::IsTerminalActive() {
        return s_terminal != nullptr;
    }

    bool Console::IsTerminal() {
        return s_terminal != nullptr;
    }

    bool Console::IsTerminalInput() {
        return s_terminal != nullptr && s_terminal->isTtyIn;
    }

    bool Console::IsTerminalOutput() {
        return s_terminal != nullptr && s_terminal->isTtyOut;
    }

    void Console::UpdateTerminalSize() {
        if (s_terminal == nullptr) {
            return;
        }

        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            s_terminal->cols = static_cast<int64_t>(csbi.srWindow.Right - csbi.srWindow.Left + 1);
            s_terminal->rows = static_cast<int64_t>(csbi.srWindow.Bottom - csbi.srWindow.Top + 1);
        }

        if (s_terminal->cols <= 0) {
            s_terminal->cols = 80;
        }
        if (s_terminal->rows <= 0) {
            s_terminal->rows = 25;
        }
    }

    void Console::TerminalResize(int64_t cols, int64_t rows) {
        if (s_terminal == nullptr || cols <= 0 || rows <= 0) {
            return;
        }
        s_terminal->cols = cols;
        s_terminal->rows = rows;
    }

    void Console::TerminalWrite(std::string_view s) {
        if (s_terminal == nullptr || !s_terminal->visible || s.empty()) {
            return;
        }
        std::fwrite(s.data(), sizeof(char), s.size(), stdout);
    }

    void Console::TerminalWriteChar(char c) {
        if (s_terminal == nullptr || !s_terminal->visible) {
            return;
        }
        std::fputc(c, stdout);
    }

    void Console::TerminalWriteLine(std::string_view s) {
        if (s_terminal == nullptr || !s_terminal->visible) {
            return;
        }
        TerminalWrite(s);
        std::fputc('\n', stdout);
    }

    void Console::TerminalSetCursor(int64_t col, int64_t row) {
        if (s_terminal == nullptr || !s_terminal->isTtyOut || !s_terminal->visible) {
            return;
        }
        if (col < 1) {
            col = 1;
        }
        if (row < 1) {
            row = 1;
        }

        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_SCREEN_BUFFER_INFO csbi{};
        SHORT maxX = 0;
        SHORT maxY = 0;
        if (GetConsoleScreenBufferInfo(hOut, &csbi)) {
            maxX = csbi.dwSize.X > 0 ? static_cast<SHORT>(csbi.dwSize.X - 1) : 0;
            maxY = csbi.dwSize.Y > 0 ? static_cast<SHORT>(csbi.dwSize.Y - 1) : 0;
        }

        COORD coord{};
        coord.X = static_cast<SHORT>(std::min<int64_t>(col - 1, maxX));
        coord.Y = static_cast<SHORT>(std::min<int64_t>(row - 1, maxY));
        SetConsoleCursorPosition(hOut, coord);
    }

    void Console::TerminalSetCursorVisible(bool visible) {
        if (s_terminal == nullptr || !s_terminal->isTtyOut || !s_terminal->visible) {
            return;
        }

        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        CONSOLE_CURSOR_INFO info{};
        if (!GetConsoleCursorInfo(hOut, &info)) {
            return;
        }
        info.bVisible = visible ? TRUE : FALSE;
        info.dwSize = s_terminal->cursorSize;
        if (info.dwSize < 1) {
            info.dwSize = 1;
        } else if (info.dwSize > 100) {
            info.dwSize = 100;
        }
        SetConsoleCursorInfo(hOut, &info);
    }

    void Console::TerminalClear(std::optional<uint8_t> backgroundColor) {
        if (s_terminal == nullptr || !s_terminal->isTtyOut || !s_terminal->visible) {
            return;
        }
        const uint8_t previousBackground = s_terminal->bg;
        if (backgroundColor) {
            TerminalSetColor(s_terminal->fg, *backgroundColor);
        }
        std::fputs("\033[2J\033[H", stdout);
        if (backgroundColor) {
            TerminalSetColor(s_terminal->fg, previousBackground);
        }
    }

    void Console::TerminalSetColor(uint8_t fg, uint8_t bg) {
        if (s_terminal == nullptr) {
            return;
        }
        s_terminal->fg = fg;
        s_terminal->bg = bg;
        if (!s_terminal->isTtyOut || !s_terminal->visible) {
            return;
        }
        const uint8_t effFg = static_cast<uint8_t>(fg & 0x0F);
        const uint8_t effBg = static_cast<uint8_t>((bg & 0x07) | (s_terminal->blinkEnabled ? 0 : ((fg & 0x10) ? 8 : 0)));
        const int fgCode = (effFg < 8) ? (30 + effFg) : (90 + (effFg - 8));
        const int bgCode = (effBg < 8) ? (40 + effBg) : (100 + (effBg - 8));
        if (s_terminal->blinkEnabled && ((fg & 0x10) != 0)) {
            std::fprintf(stdout, "\033[%d;%d;5m", fgCode, bgCode);
        } else {
            std::fprintf(stdout, "\033[%d;%dm", fgCode, bgCode);
        }
    }

    void Console::TerminalFlush() {
        std::fflush(stdout);
    }

    void Console::SetBlink(bool enabled) {
        if (s_terminal == nullptr) {
            return;
        }
        s_terminal->blinkEnabled = enabled;
        TerminalSetColor(s_terminal->fg, s_terminal->bg);
    }

    bool Console::GetBlink() {
        return s_terminal != nullptr && s_terminal->blinkEnabled;
    }

    void Console::SetVisible(bool visible) {
        if (s_terminal == nullptr) {
            return;
        }
        s_terminal->visible = visible;
        if (visible) {
            TerminalSetCursorVisible(s_terminal->cursorVisible);
        }
    }

    bool Console::IsVisible() {
        return s_terminal != nullptr && s_terminal->visible;
    }

    void Console::ConsoleCursor(int32_t visible, int32_t size) {
        if (s_terminal == nullptr) {
            return;
        }
        if (visible >= 0) {
            s_terminal->cursorVisible = visible != 0;
        }
        if (size >= 0 && size <= 100) {
            s_terminal->cursorSize = static_cast<uint8_t>(size);
        }
        TerminalSetCursorVisible(s_terminal->cursorVisible);
    }

    void Console::ConsoleFont(const char *name, int32_t size) {
        if (s_terminal == nullptr || !s_terminal->isTtyOut || name == nullptr || size <= 0) {
            return;
        }

        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        if (hOut == INVALID_HANDLE_VALUE || hOut == nullptr) {
            return;
        }

        CONSOLE_FONT_INFOEX info{};
        info.cbSize = sizeof(info);
        info.nFont = 0;
        info.FontFamily = FF_DONTCARE;
        info.FontWeight = FW_NORMAL;
        info.dwFontSize.X = 0;
        info.dwFontSize.Y = static_cast<SHORT>(size);

        std::wstring faceName;
        faceName.resize(LF_FACESIZE);
        const int converted = MultiByteToWideChar(CP_UTF8, 0, name, -1, faceName.data(), LF_FACESIZE);
        if (converted > 0) {
            faceName.resize(static_cast<std::size_t>(converted - 1));
        } else {
            faceName.clear();
        }
        if (faceName.size() >= LF_FACESIZE) {
            faceName.resize(LF_FACESIZE - 1);
        }
        for (std::size_t i = 0; i < faceName.size(); ++i) {
            info.FaceName[i] = faceName[i];
        }
        info.FaceName[faceName.size()] = L'\0';

        SetCurrentConsoleFontEx(hOut, FALSE, &info);
    }

    void Console::ConsoleTitle(const char *title) {
        if (title == nullptr) {
            return;
        }

        std::wstring wtitle;
        const int needed = MultiByteToWideChar(CP_UTF8, 0, title, -1, nullptr, 0);
        if (needed > 0) {
            wtitle.resize(static_cast<std::size_t>(needed));
            MultiByteToWideChar(CP_UTF8, 0, title, -1, wtitle.data(), needed);
            wtitle.resize(static_cast<std::size_t>(needed - 1));
        }
        SetConsoleTitleW(wtitle.c_str());
    }

    void Console::SetControlChr(bool off) {
        if (s_terminal != nullptr) {
            s_terminal->controlChrOff = off;
        }
    }

    int32_t Console::ControlChr() {
        return (s_terminal != nullptr && s_terminal->controlChrOff) ? -1 : 0;
    }

    bool Console::ControlChrOff() {
        return s_terminal != nullptr && s_terminal->controlChrOff;
    }

    int64_t Console::TerminalWidth() {
        if (s_terminal != nullptr) {
            UpdateTerminalSize();
            return s_terminal->cols;
        }
        return 80;
    }

    int64_t Console::Width() {
        if (ShouldUseTerminal()) {
            UpdateTerminalSize();
            return s_terminal->cols;
        }
        if (Graphics::GetDest() != 0) {
            if (Graphics::IsTextMode()) {
                return Graphics::GetWidth(Graphics::GetDest());
            }
            return Graphics::GetWidth(Graphics::GetDest()) / CellWidth;
        }
        return 80;
    }

    int64_t Console::Height() {
        if (ShouldUseTerminal()) {
            UpdateTerminalSize();
            return s_terminal->rows;
        }
        if (Graphics::GetDest() != 0) {
            if (Graphics::IsTextMode()) {
                return Graphics::GetHeight(Graphics::GetDest());
            }
            return Graphics::GetHeight(Graphics::GetDest()) / CellHeight;
        }
        return 25;
    }

    void Console::Width(int64_t cols, int64_t rows) {
        if (cols <= 0 || rows <= 0) {
            return;
        }
        if (ShouldUseTerminal()) {
            TerminalResize(cols, rows);
            return;
        }
        Graphics::Width(cols, rows);
    }

    int64_t Console::ScreenWidth() {
        if (ShouldUseTerminal()) {
            UpdateTerminalSize();
            return s_terminal->cols;
        }
        if (Graphics::GetDest() != 0) {
            return Graphics::GetWidth(Graphics::GetDest());
        }
        return 640;
    }

    int64_t Console::ScreenHeight() {
        if (ShouldUseTerminal()) {
            UpdateTerminalSize();
            return s_terminal->rows;
        }
        if (Graphics::GetDest() != 0) {
            return Graphics::GetHeight(Graphics::GetDest());
        }
        return 480;
    }

    void Console::SetColor(int32_t fg, int32_t bg, int32_t border) {
        (void)border;
        if (ShouldUseTerminal()) {
            if (fg >= 0 && fg <= 255) {
                s_terminal->fg = static_cast<uint8_t>(fg);
            }
            if (bg >= 0 && bg <= 255) {
                s_terminal->bg = static_cast<uint8_t>(bg);
            }
            TerminalSetColor(s_terminal->fg, s_terminal->bg);
            TerminalFlush();
            Graphics::SetColor(fg, bg, border);
            return;
        }
        Graphics::SetColor(fg, bg, border);
    }

    void Console::FeedInput(char c) {
        if (s_inputClosed) {
            return;
        }

        const bool outputToTerminal = s_terminal != nullptr && s_terminal->isTtyOut;

        if (c == '\r' || c == '\n') {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            s_inputBuffer.push_back('\r');
            if (outputToTerminal) {
                TerminalWrite("\n");
            }
            s_inputCv.notify_all();
            return;
        }

        if (c == '\b' || c == 0x7F) {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            if (!s_inputBuffer.empty() && s_inputBuffer.back() != '\r') {
                s_inputBuffer.pop_back();
                if (outputToTerminal) {
                    TerminalWrite("\b \b");
                }
            }
            s_inputCv.notify_all();
            return;
        }

        const unsigned char uc = static_cast<unsigned char>(c);
        if (uc >= 0x20 && uc != 0x7F) {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            s_inputBuffer.push_back(c);
            if (outputToTerminal) {
                TerminalWriteChar(c);
            }
            s_inputCv.notify_all();
            return;
        }

        // Drop other control characters for now.
    }

    void Console::Poll() {
        if (s_terminal == nullptr || !s_terminal->isTtyIn) {
            return;
        }

        HANDLE hIn = GetStdHandle(STD_INPUT_HANDLE);
        DWORD count = 0;
        bool wrote = false;
        while (GetNumberOfConsoleInputEvents(hIn, &count) && count > 0) {
            INPUT_RECORD record{};
            DWORD read = 0;
            if (!ReadConsoleInputA(hIn, &record, 1, &read) || read == 0) {
                break;
            }

            if (record.EventType == KEY_EVENT) {
                const auto &keyEvent = record.Event.KeyEvent;
                int32_t scanCode = static_cast<int32_t>(keyEvent.wVirtualScanCode);
                if (!keyEvent.bKeyDown) {
                    scanCode = -scanCode;
                }
                {
                    std::lock_guard<std::mutex> lock(s_inputMutex);
                    s_consoleKeyQueue.push_back(scanCode);
                }

                if (keyEvent.bKeyDown && keyEvent.uChar.AsciiChar != 0) {
                    FeedInput(keyEvent.uChar.AsciiChar);
                    wrote = true;
                } else if (keyEvent.bKeyDown && keyEvent.uChar.AsciiChar == 0 && keyEvent.wVirtualScanCode != 0) {
                    const WORD vk = keyEvent.wVirtualKeyCode;
                    if (vk != VK_SHIFT && vk != VK_CONTROL && vk != VK_MENU && vk != VK_CAPITAL && vk != VK_NUMLOCK && vk != VK_SCROLL && vk != VK_LWIN &&
                        vk != VK_RWIN) {
                        std::lock_guard<std::mutex> lock(s_inputMutex);
                        s_inputBuffer.push_back('\0');
                        s_inputBuffer.push_back(static_cast<char>(keyEvent.wVirtualScanCode & 0xFF));
                        s_inputCv.notify_all();
                    }
                }
            } else if (record.EventType == WINDOW_BUFFER_SIZE_EVENT) {
                UpdateTerminalSize();
            }
        }

        if (wrote && s_terminal != nullptr && s_terminal->isTtyOut) {
            TerminalFlush();
        }
    }

    int32_t Console::ReadChar() {
        std::lock_guard<std::mutex> lock(s_inputMutex);
        if (s_inputBuffer.empty()) {
            return -1;
        }
        const char c = s_inputBuffer.front();
        s_inputBuffer.erase(s_inputBuffer.begin());
        return static_cast<int32_t>(static_cast<unsigned char>(c));
    }

    DString Console::ReadLine() {
        std::unique_lock<std::mutex> lock(s_inputMutex);
        s_inputCv.wait(lock, []() { return s_inputClosed || s_inputBuffer.find('\r') != std::string::npos; });

        if (s_inputBuffer.empty() && s_inputClosed) {
            return DString("");
        }

        const std::size_t pos = s_inputBuffer.find('\r');
        if (pos == std::string::npos) {
            std::string line = s_inputBuffer;
            s_inputBuffer.clear();
            return DString(line);
        }

        std::string line = s_inputBuffer.substr(0, pos);
        s_inputBuffer.erase(0, pos + 1);
        return DString(line);
    }

    bool Console::InputWaiting() {
        std::lock_guard<std::mutex> lock(s_inputMutex);
        return !s_inputBuffer.empty();
    }

    void Console::ClearInputBuffer() {
        std::lock_guard<std::mutex> lock(s_inputMutex);
        s_inputBuffer.clear();
        HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
        if (hStdin != INVALID_HANDLE_VALUE && hStdin != nullptr) {
            FlushConsoleInputBuffer(hStdin);
        }
    }

} // namespace QBX

#endif // _WIN32
