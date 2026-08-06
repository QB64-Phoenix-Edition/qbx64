#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

#include <iostream>
#include <string>

namespace QBC {

    void Console::Cls() {
        if (IsTerminal()) {
            TerminalClear();
            textCursorCol = 0;
            TerminalFlush();
            return;
        }
        if (Graphics::IsActive()) {
            Graphics::Cls();
            textCursorX = 0;
            textCursorY = 0;
            return;
        }

        std::cout << "\x1b[2J\x1b[H";
        textCursorCol = 0;
    }

} // namespace QBC
