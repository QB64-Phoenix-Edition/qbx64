#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"

#include <string>

namespace QBC {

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

    void Console::PrintSpc(int64_t count) {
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

    bool Console::ShouldUseTerminal() {
        if (IsConsoleOnly()) {
            return true;
        }
        if (!IsTerminal()) {
            return false;
        }
        return Graphics::IsConsoleImage(Graphics::GetDest());
    }

} // namespace QBC
