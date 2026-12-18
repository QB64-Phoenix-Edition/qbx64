// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_console.hpp"
#include "diagnostics/qbx_error.hpp"

#include <iostream>
#include <string>

namespace QBX {

    void Console::Echo(std::string_view s, bool newline) {
        if (Error::IsPending()) {
            return;
        }
        const std::string text(s);
        const std::string &output = Console::ControlChrOff() ? FilterControlCharacters(text) : text;
        std::cout << output;
        AdvanceTextCursor(output, textCursorCol, textCursorRow);
        if (newline) {
            std::cout << '\n';
            textCursorCol = 0;
            ++textCursorRow;
        }
        std::cout.flush();
    }

    void Console::EchoNewline() {
        if (Error::IsPending()) {
            return;
        }
        std::cout << '\n';
        textCursorCol = 0;
        ++textCursorRow;
        std::cout.flush();
    }

    void Console::EchoTab(int64_t column) {
        if (Error::IsPending()) {
            return;
        }
        constexpr int64_t ColumnWidth = 14;
        int64_t currentCol = textCursorCol;
        int64_t xsize = TerminalWidth();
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
                std::cout << '\n';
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
        std::cout.flush();
    }

    void Console::EchoSpc(int64_t count) {
        if (Error::IsPending()) {
            return;
        }
        if (count < 0) {
            count = 0;
        }
        const int64_t xsize = TerminalWidth();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<std::size_t>(count), ' ');
            Echo(DString(pad), false);
        }
    }

    void Console::Echo(int64_t i, bool newline) {
        Echo(DString(String::FormatPrintInt(i)), newline);
    }

    void Console::Echo(uint64_t i, bool newline) {
        Echo(DString(String::FormatPrintUInt(i)), newline);
    }

    void Console::Echo(long double f, bool newline) {
        Echo(DString(String::FormatPrintFloat(static_cast<double>(f))), newline);
    }

    void Console::Echo(bool b, bool newline) {
        Echo(b ? static_cast<int64_t>(-1) : static_cast<int64_t>(0), newline);
    }

} // namespace QBX
