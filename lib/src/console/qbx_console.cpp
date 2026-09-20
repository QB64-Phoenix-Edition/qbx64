#include "../qbx_console.hpp"
#include "../qbx_error.hpp"
#include "../qbx_graphics.hpp"

#include <string>

namespace QBX {

    int32_t Console::inputVariableTypes[256] = {};
    void *Console::inputVariableOffsets[256] = {};
    int64_t Console::textCursorX = 0;
    int64_t Console::textCursorY = 0;
    int64_t Console::textCursorCol = 0;

    Console::Mode Console::s_mode = Console::Mode::None;
    ConsoleTerminalData *Console::s_terminal = nullptr;

    std::mutex Console::s_inputMutex;
    std::condition_variable Console::s_inputCv;
    std::string Console::s_inputBuffer;
    bool Console::s_inputClosed = false;
    std::deque<int32_t> Console::s_consoleKeyQueue;

    void Console::PrintSpc(int64_t count) {
        if (IsLprintMode())
            return;
        if (Error::IsPending()) {
            return;
        }
        if (count < 0) {
            count = 0;
        }
        const int64_t xsize = Width();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<std::size_t>(count), ' ');
            Print(DString(pad), false);
        }
    }

    void Console::AdvanceTextCursor(std::string_view text, int64_t &cursorCol) {
        for (char ch : text) {
            if (ch == '\n') {
                cursorCol = 0;
            } else if (ch != '\r') {
                ++cursorCol;
            }
        }
    }

    std::string Console::FilterControlCharacters(std::string_view text) {
        std::string filtered;
        filtered.reserve(text.size());
        for (unsigned char ch : text) {
            if (ch < 0x20) {
                filtered.push_back(' ');
            } else {
                filtered.push_back(static_cast<char>(ch));
            }
        }
        return filtered;
    }

    static bool g_lprintMode = false;

    void Console::SetLprintMode(bool enabled) {
        g_lprintMode = enabled;
    }

    bool Console::IsLprintMode() {
        return g_lprintMode;
    }

    bool Console::ShouldUseTerminal() {
        if (IsConsoleOnly() && !Graphics::IsTextMode(Graphics::GetDest())) {
            return true;
        }
        if (!IsTerminal()) {
            return false;
        }
        return Graphics::IsConsoleImage(Graphics::GetDest());
    }

    int32_t Console::ConsoleInput() {
#ifdef _WIN32
        std::lock_guard<std::mutex> lock(s_inputMutex);
        return s_consoleKeyQueue.empty() ? 0 : 1;
#else
        return 0;
#endif
    }

    int32_t Console::Cinp() {
#ifdef _WIN32
        std::lock_guard<std::mutex> lock(s_inputMutex);
        if (s_consoleKeyQueue.empty()) {
            return 0;
        }
        const int32_t code = s_consoleKeyQueue.front();
        s_consoleKeyQueue.pop_front();
        return code;
#else
        return 0;
#endif
    }

} // namespace QBX
