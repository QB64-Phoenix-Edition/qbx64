#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

namespace QBX {

    void Console::Locate(int64_t row, int64_t col, int32_t visible) {
        if (ShouldUseTerminal()) {
            if (row > 0 && col > 0) {
                TerminalSetCursor(col, row);
                textCursorCol = col;
            }
            if (visible >= 0) {
                TerminalSetCursorVisible(visible != 0);
            }
            TerminalFlush();
            return;
        }
        if (Graphics::IsTextMode()) {
            Graphics::Locate(row, col, visible);
        } else if (row > 0 && col > 0) {
            textCursorX = (col - 1) * CellWidth;
            textCursorY = (row - 1) * CellHeight;
        }
    }

} // namespace QBX
