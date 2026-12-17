// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "graphics/qbx_graphics.hpp"

#include <iostream>
#include <string>

namespace QBX {

    void Console::PrintTab(int64_t column) {
        if (Error::IsPending()) {
            return;
        }
        if (IsLprintMode()) {
            LprintTab(column);
            return;
        }
        constexpr int64_t ColumnWidth = 14;

        if (ShouldUseTerminal()) {
            int64_t currentCol = textCursorCol;
            int64_t xsize = Width();
            int64_t targetCol = 0;
            if (column < 0) {
                targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
            } else {
                targetCol = column - 1;
                if (targetCol < 0) {
                    targetCol = 0;
                }
                if (xsize > 0) {
                    targetCol %= xsize;
                }
                if (targetCol < currentCol) {
                    TerminalWrite("\n");
                    textCursorCol = 0;
                    ++textCursorRow;
                    currentCol = 0;
                    targetCol = 0;
                }
            }

            if (targetCol > currentCol) {
                const int64_t spaces = targetCol - currentCol;
                std::string pad(static_cast<std::size_t>(spaces), ' ');
                TerminalWrite(pad);
                textCursorCol += spaces;
            }
            TerminalFlush();
            return;
        }

        if (Graphics::IsActive() && Graphics::IsTextMode()) {
            const int64_t xsize = Width();
            if (xsize <= 0) {
                return;
            }

            int64_t currentCol = Graphics::CursorCol() - 1;
            if (currentCol < 0) {
                currentCol = 0;
            }
            int64_t targetCol = 0;

            if (column < 0) {
                targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
                if (targetCol >= xsize) {
                    targetCol = 0;
                    Graphics::PrintString("\n", false);
                    currentCol = 0;
                }
            } else {
                targetCol = column - 1;
                if (targetCol < 0) {
                    targetCol = 0;
                }
                if (xsize > 0) {
                    targetCol %= xsize;
                }
                if (targetCol < currentCol) {
                    Graphics::PrintString("\n", false);
                    currentCol = 0;
                }
            }

            if (targetCol > currentCol) {
                const std::string pad(static_cast<std::size_t>(targetCol - currentCol), ' ');
                Graphics::PrintString(pad.c_str(), false);
            }
            return;
        }

        if (Graphics::IsActive()) {
            int64_t currentCol = textCursorX / CellWidth;
            int64_t xsize = Width();
            int64_t targetCol = 0;
            if (column < 0) {
                targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
            } else {
                targetCol = column - 1;
                if (targetCol < 0) {
                    targetCol = 0;
                }
                if (xsize > 0) {
                    targetCol %= xsize;
                }
                if (targetCol < currentCol) {
                    textCursorX = 0;
                    textCursorY += CellHeight;
                    currentCol = 0;
                }
            }
            textCursorX = targetCol * CellWidth;
            return;
        }

        int64_t currentCol = textCursorCol;
        int64_t xsize = Width();
        int64_t targetCol = 0;
        if (column < 0) {
            targetCol = ((currentCol / ColumnWidth) + 1) * ColumnWidth;
        } else {
            targetCol = column - 1;
            if (targetCol < 0) {
                targetCol = 0;
            }
            if (xsize > 0) {
                targetCol %= xsize;
            }
            if (targetCol < currentCol) {
                std::cout << std::endl;
                textCursorCol = 0;
                ++textCursorRow;
                currentCol = 0;
                targetCol = 0;
            }
        }

        if (targetCol > currentCol) {
            const int64_t spaces = targetCol - currentCol;
            std::string pad(static_cast<std::size_t>(spaces), ' ');
            std::cout << pad;
            textCursorCol += spaces;
        }
    }

} // namespace QBX
