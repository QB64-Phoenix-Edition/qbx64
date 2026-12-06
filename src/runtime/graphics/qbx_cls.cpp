#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

#include <iostream>
#include <string>

namespace QBX {

    void Console::Cls() {
        if (ShouldUseTerminal()) {
            TerminalClear();
            textCursorCol = 0;
            textCursorRow = 0;
            TerminalFlush();
            return;
        }
        if (Graphics::GetDest() != 0) {
            Graphics::Cls();
            textCursorX = 0;
            textCursorY = 0;
            return;
        }

        std::cout << "\x1b[2J\x1b[H";
        textCursorCol = 0;
        textCursorRow = 0;
    }

} // namespace QBX
