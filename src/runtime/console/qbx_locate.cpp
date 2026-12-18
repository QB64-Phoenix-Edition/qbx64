// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_console.hpp"
#include "graphics/qbx_graphics.hpp"

namespace QBX {

    void Console::Locate(int64_t row, int64_t col, int32_t visible) {
        if (ShouldUseTerminal()) {
            if (row > 0 && col > 0) {
                TerminalSetCursor(col, row);
                textCursorCol = col - 1;
                textCursorRow = row - 1;
            }
            if (visible >= 0) {
                TerminalSetCursorVisible(visible != 0);
            }
            TerminalFlush();
            return;
        }
        if (Graphics::IsTextMode()) {
            Graphics::Locate(row, col, visible);
        } else if (Graphics::IsActive()) {
            if (row > 0 && col > 0) {
                textCursorX = (col - 1) * CellWidth;
                textCursorY = (row - 1) * CellHeight;
            }
        } else if (row > 0 && col > 0) {
            textCursorCol = col - 1;
            textCursorRow = row - 1;
        }
    }

    int64_t Console::CursorRow() {
        if (!ShouldUseTerminal() && Graphics::GetDest() != 0) {
            if (Graphics::IsTextMode()) {
                return Graphics::CursorRow();
            }
            if (Graphics::IsActive()) {
                return (textCursorY / CellHeight) + 1;
            }
        }
        return textCursorRow + 1;
    }

    int64_t Console::CursorCol() {
        if (!ShouldUseTerminal() && Graphics::GetDest() != 0) {
            if (Graphics::IsTextMode()) {
                return Graphics::CursorCol();
            }
            if (Graphics::IsActive()) {
                return (textCursorX / CellWidth) + 1;
            }
        }
        return textCursorCol + 1;
    }

} // namespace QBX
