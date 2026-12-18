// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#ifndef _WIN32

#    include "qbx_console.hpp"
#    include "graphics/qbx_graphics.hpp"

#    include <csignal>
#    include <cstdio>
#    include <cstring>
#    include <fcntl.h>
#    include <poll.h>
#    include <sys/ioctl.h>
#    include <termios.h>
#    include <unistd.h>

#    include <condition_variable>
#    include <cstdlib>
#    include <mutex>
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
        volatile sig_atomic_t sigwinch = 0;
        termios savedTermios{};
        struct sigaction oldAction{};
        uint8_t fg = 7;
        uint8_t bg = 0;
        bool blinkEnabled = true;
        bool controlChrOff = false;
    };

    namespace {

        ConsoleTerminalData *g_activeTerminal = nullptr;

        void SigwinchHandler(int) {
            if (g_activeTerminal) {
                g_activeTerminal->sigwinch = 1;
            }
        }

        void AnsiColorCode(uint8_t fg, uint8_t bg, bool blink) {
            const int fgCode = (fg < 8) ? (30 + fg) : (90 + (fg - 8));
            const int bgCode = (bg < 8) ? (40 + bg) : (100 + (bg - 8));
            if (blink) {
                std::fprintf(stdout, "\033[%d;%d;5m", fgCode, bgCode);
            } else {
                std::fprintf(stdout, "\033[%d;%dm", fgCode, bgCode);
            }
        }

    } // namespace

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
        s_terminal->isTtyIn = ::isatty(STDIN_FILENO) != 0;
        s_terminal->isTtyOut = ::isatty(STDOUT_FILENO) != 0;
        s_terminal->visible = true;
        s_terminal->cursorVisible = true;
        s_terminal->cursorSize = 25;

        if (s_terminal->isTtyIn) {
            if (::tcgetattr(STDIN_FILENO, &s_terminal->savedTermios) == 0) {
                termios raw = s_terminal->savedTermios;
                raw.c_iflag &= ~static_cast<tcflag_t>(ICRNL | IXON);
                raw.c_lflag &= ~static_cast<tcflag_t>(ECHO | ICANON | IEXTEN | ISIG);
                raw.c_cc[VMIN] = 0;
                raw.c_cc[VTIME] = 0;
                ::tcsetattr(STDIN_FILENO, TCSANOW, &raw);
            }
        }

        if (s_terminal->isTtyOut) {
            // Show the cursor and enable mouse tracking on supporting terminals.
            std::fputs("\033[?25h", stdout);
            std::fflush(stdout);
        }

        if (s_terminal->isTtyIn || s_terminal->isTtyOut) {
            g_activeTerminal = s_terminal;
            struct sigaction sa{};
            sa.sa_handler = SigwinchHandler;
            sigemptyset(&sa.sa_mask);
            sa.sa_flags = SA_RESTART;
            sigaction(SIGWINCH, &sa, &s_terminal->oldAction);
        }

        UpdateTerminalSize();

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

        if (s_terminal->isTtyIn) {
            ::tcsetattr(STDIN_FILENO, TCSANOW, &s_terminal->savedTermios);
        }

        if (s_terminal->isTtyOut) {
            // Reset colors and show the cursor.
            std::fputs("\033[0m\033[?25h", stdout);
            std::fflush(stdout);
        }

        if (g_activeTerminal == s_terminal) {
            g_activeTerminal = nullptr;
            if (s_terminal->isTtyIn || s_terminal->isTtyOut) {
                sigaction(SIGWINCH, &s_terminal->oldAction, nullptr);
            }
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

        struct winsize ws{};
        if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
            s_terminal->cols = ws.ws_col ? ws.ws_col : 80;
            s_terminal->rows = ws.ws_row ? ws.ws_row : 25;
        } else {
            s_terminal->cols = 80;
            s_terminal->rows = 25;
        }
    }

    void Console::TerminalResize(int64_t cols, int64_t rows) {
        if (s_terminal == nullptr || cols <= 0 || rows <= 0) {
            return;
        }
        s_terminal->cols = cols;
        s_terminal->rows = rows;
        if (s_terminal->isTtyOut && s_terminal->visible) {
            // Try to inform the terminal of the requested size (XTWINOPS).
            std::fprintf(stdout, "\033[8;%d;%dt", static_cast<int>(rows), static_cast<int>(cols));
            std::fflush(stdout);
        }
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
        std::fprintf(stdout, "\033[%d;%dH", static_cast<int>(row), static_cast<int>(col));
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

    void Console::TerminalSetCursorVisible(bool visible) {
        if (s_terminal == nullptr || !s_terminal->isTtyOut || !s_terminal->visible) {
            return;
        }
        std::fputs(visible ? "\033[?25h" : "\033[?25l", stdout);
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
        AnsiColorCode(effFg, effBg, s_terminal->blinkEnabled && ((fg & 0x10) != 0));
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
        (void)name;
        (void)size;
        // Console font changes are not supported on POSIX platforms per QB64-PE docs.
    }

    void Console::ConsoleTitle(const char *title) {
        if (s_terminal == nullptr || !s_terminal->isTtyOut || title == nullptr) {
            return;
        }
        std::string sanitized;
        for (const unsigned char *p = reinterpret_cast<const unsigned char *>(title); *p != '\0'; ++p) {
            if (*p >= 0x20 && *p != 0x7F) {
                sanitized.push_back(static_cast<char>(*p));
            }
        }
        std::fprintf(stdout, "\033]0;%s\007", sanitized.c_str());
        std::fflush(stdout);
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

    namespace {

        int32_t AsciiToAtScanCode(unsigned char uc) {
            if (uc == '\r' || uc == '\n') {
                return 28;
            }
            if (uc == '\b' || uc == 0x7F) {
                return 14;
            }
            if (uc == '\t') {
                return 15;
            }
            if (uc == 0x1B) {
                return 1;
            }
            if (uc == ' ') {
                return 57;
            }
            static constexpr int32_t Table[95] = {
                57, 2,  40, 4,  5,  6,  8,  40, 10, 11, 9,  13, 51, 12, 52, 53, // ' '..'/'
                11, 2,  3,  4,  5,  6,  7,  8,  9,  10, 39, 39, 51, 13, 52, 53, // '0'..'?'
                3,  30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, // '@'..'O'
                25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44, 26, 43, 27, 7,  12, // 'P'..'_'
                41, 30, 48, 46, 32, 18, 33, 34, 35, 23, 36, 37, 38, 50, 49, 24, // '`'..'o'
                25, 16, 19, 31, 20, 22, 47, 17, 45, 21, 44, 26, 43, 27, 41      // 'p'..'~'
            };
            if (uc >= 0x20 && uc <= 0x7E) {
                return Table[uc - 0x20];
            }
            return 0;
        }

    } // namespace

    void Console::FeedInput(char c) {
        if (s_inputClosed) {
            return;
        }

        const bool outputToTerminal = s_terminal != nullptr && s_terminal->isTtyOut;
        const int32_t scanCode = AsciiToAtScanCode(static_cast<unsigned char>(c));

        if (c == '\r' || c == '\n') {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            s_inputBuffer.push_back('\r');
            if (scanCode != 0) {
                s_consoleKeyQueue.push_back(scanCode);
                s_consoleKeyQueue.push_back(-scanCode);
            }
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
            if (scanCode != 0) {
                s_consoleKeyQueue.push_back(scanCode);
                s_consoleKeyQueue.push_back(-scanCode);
            }
            s_inputCv.notify_all();
            return;
        }

        const unsigned char uc = static_cast<unsigned char>(c);
        if (uc >= 0x20 && uc != 0x7F) {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            s_inputBuffer.push_back(c);
            if (scanCode != 0) {
                s_consoleKeyQueue.push_back(scanCode);
                s_consoleKeyQueue.push_back(-scanCode);
            }
            if (outputToTerminal) {
                TerminalWriteChar(c);
            }
            s_inputCv.notify_all();
            return;
        }

        if (c == '\t') {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            s_inputBuffer.push_back('\t');
            s_consoleKeyQueue.push_back(15);
            s_consoleKeyQueue.push_back(-15);
            s_inputCv.notify_all();
            return;
        }

        // Drop other control characters for now.
    }

    void Console::Poll() {
        if (s_terminal == nullptr) {
            return;
        }

        if (s_terminal->sigwinch != 0) {
            s_terminal->sigwinch = 0;
            UpdateTerminalSize();
        }

        if (!s_terminal->isTtyIn) {
            return;
        }

        struct pollfd pfd{STDIN_FILENO, POLLIN, 0};
        if (::poll(&pfd, 1, 0) <= 0) {
            return;
        }

        char buf[256];
        const ssize_t n = ::read(STDIN_FILENO, buf, sizeof(buf) - 1);
        if (n > 0) {
            auto pushExtKey = [](unsigned char scanCode) {
                std::lock_guard<std::mutex> lock(s_inputMutex);
                s_inputBuffer.push_back('\0');
                s_inputBuffer.push_back(static_cast<char>(scanCode));
                s_consoleKeyQueue.push_back(static_cast<int32_t>(scanCode));
                s_consoleKeyQueue.push_back(-static_cast<int32_t>(scanCode));
                s_inputCv.notify_all();
            };

            for (ssize_t i = 0; i < n; ++i) {
                if (buf[i] == 0x1B && i + 2 < n && buf[i + 1] == '[') {
                    const char code = buf[i + 2];
                    if (code == 'A') {
                        pushExtKey(72); // Up
                        i += 2;
                        continue;
                    }
                    if (code == 'B') {
                        pushExtKey(80); // Down
                        i += 2;
                        continue;
                    }
                    if (code == 'C') {
                        pushExtKey(77); // Right
                        i += 2;
                        continue;
                    }
                    if (code == 'D') {
                        pushExtKey(75); // Left
                        i += 2;
                        continue;
                    }
                    if (code == 'H') {
                        pushExtKey(71); // Home
                        i += 2;
                        continue;
                    }
                    if (code == 'F') {
                        pushExtKey(79); // End
                        i += 2;
                        continue;
                    }
                    if (i + 3 < n && buf[i + 3] == '~') {
                        unsigned char sc = 0;
                        if (code == '2')
                            sc = 82; // Insert
                        else if (code == '3')
                            sc = 83; // Delete
                        else if (code == '5')
                            sc = 73; // Page Up
                        else if (code == '6')
                            sc = 81; // Page Down
                        if (sc != 0) {
                            pushExtKey(sc);
                            i += 3;
                            continue;
                        }
                    }
                } else if (buf[i] == 0x1B && i + 2 < n && buf[i + 1] == 'O') {
                    const char code = buf[i + 2];
                    if (code >= 'P' && code <= 'S') {
                        pushExtKey(static_cast<unsigned char>(59 + (code - 'P'))); // F1..F4
                        i += 2;
                        continue;
                    }
                } else if (buf[i] == 0x1B && i + 1 == n) {
                    std::lock_guard<std::mutex> lock(s_inputMutex);
                    s_inputBuffer.push_back('\x1B');
                    s_consoleKeyQueue.push_back(1);
                    s_consoleKeyQueue.push_back(-1);
                    s_inputCv.notify_all();
                    continue;
                }
                FeedInput(buf[i]);
            }
            TerminalFlush();
        } else if (n == 0) {
            std::lock_guard<std::mutex> lock(s_inputMutex);
            s_inputClosed = true;
            s_inputCv.notify_all();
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
    }

} // namespace QBX

#endif // _WIN32
