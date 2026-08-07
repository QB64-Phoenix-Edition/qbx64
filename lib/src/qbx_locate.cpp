#include "qbx_console.hpp"
#include "qbx_graphics.hpp"

namespace QBC {

    void Console::Locate(int64_t row, int64_t col, int32_t visible) {
        if (IsTerminal()) {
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
        if (Graphics::IsActive()) {
            Graphics::Locate(row, col, visible);
        }
    }

} // namespace QBC
