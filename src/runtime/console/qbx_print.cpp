// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"
#include "graphics/qbx_graphics.hpp"

#include <cstdio>
#include <iostream>
#include <string>

namespace QBX {

    void Console::Print(std::string_view s, bool newline) {
        if (Error::IsPending()) {
            return;
        }
        const std::string text(s);
        const std::string &output = Console::ControlChrOff() ? FilterControlCharacters(text) : text;
        if (IsLprintMode()) {
            LprintAppend(output, newline);
            return;
        }
        if (ShouldUseTerminal()) {
            TerminalWrite(output);
            AdvanceTextCursor(output, textCursorCol, textCursorRow);
            if (newline) {
                TerminalWrite("\n");
                textCursorCol = 0;
                ++textCursorRow;
            }
            TerminalFlush();
            return;
        }
        if (Graphics::GetDest() != 0) {
            if (Graphics::IsTextMode()) {
                Graphics::PrintString(text.c_str(), newline);
            } else if (Graphics::IsActive()) {
                Graphics::PrintText(text.c_str(), textCursorX, textCursorY);
                textCursorX += static_cast<int64_t>(text.size()) * CellWidth;
                if (newline) {
                    textCursorX = 0;
                    textCursorY += CellHeight;
                }
            }
            if (Graphics::IsActive() && Graphics::AutoDisplay()) {
                Graphics::Present();
            }
            return;
        }
        std::cout << output;
        AdvanceTextCursor(output, textCursorCol, textCursorRow);
        if (newline) {
            std::cout << std::endl;
            textCursorCol = 0;
            ++textCursorRow;
        }
    }

    void Console::Print(int64_t i, bool newline) {
        Print(DString(String::FormatPrintInt(i)), newline);
    }

    void Console::Print(uint64_t i, bool newline) {
        Print(DString(String::FormatPrintUInt(i)), newline);
    }

    void Console::Print(long double f, bool newline) {
        Print(DString(String::FormatPrintFloat(static_cast<double>(f))), newline);
    }

    void Console::Print(bool b, bool newline) {
        Print(b ? static_cast<int64_t>(-1) : static_cast<int64_t>(0), newline);
    }

    void Console::PrintNewline() {
        if (Error::IsPending()) {
            return;
        }
        if (IsLprintMode()) {
            LprintAppend("", true);
            return;
        }
        if (ShouldUseTerminal()) {
            TerminalWrite("\n");
            textCursorCol = 0;
            ++textCursorRow;
            TerminalFlush();
            return;
        }
        if (Graphics::GetDest() != 0) {
            if (Graphics::IsTextMode()) {
                Graphics::PrintString("", true);
            } else if (Graphics::IsActive()) {
                textCursorX = 0;
                textCursorY += CellHeight;
            }
            if (Graphics::IsActive() && Graphics::AutoDisplay()) {
                Graphics::Present();
            }
            return;
        }
        std::cout << std::endl;
        textCursorCol = 0;
        ++textCursorRow;
    }

} // namespace QBX
