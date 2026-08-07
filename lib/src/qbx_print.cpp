#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"

#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace QBC {

    namespace {

        std::string FormatPrintInt(int64_t i) {
            std::string out;
            if (i >= 0) {
                out.push_back(' ');
            }
            out += std::to_string(i);
            out.push_back(' ');
            return out;
        }

        std::string FormatPrintUInt(uint64_t i) {
            return " " + std::to_string(i) + " ";
        }

        std::string FormatPrintFloat(long double f) {
            std::string out = DString::Str(static_cast<double>(f)).Data();
            for (char &ch : out) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            out.push_back(' ');
            return out;
        }

        void AdvanceTextCursor(const std::string &text, int64_t &cursorCol) {
            for (char ch : text) {
                if (ch == '\n') {
                    cursorCol = 0;
                } else if (ch != '\r') {
                    ++cursorCol;
                }
            }
        }

    } // namespace

    void Console::Print(std::string_view s, bool newline) {
        if (Error::IsPending()) {
            return;
        }
        const std::string text(s);
        if (IsConsoleOnly() || (IsTerminal() && (!Graphics::IsActive() || Graphics::GetDest() < 0))) {
            TerminalWrite(text);
            AdvanceTextCursor(text, textCursorCol);
            if (newline) {
                TerminalWrite("\n");
                textCursorCol = 0;
            }
            TerminalFlush();
            return;
        }
        if (Graphics::IsActive() && Graphics::GetDest() >= 0) {
            if (Graphics::IsTextMode()) {
                Graphics::PrintString(text.c_str(), newline);
            } else {
                Graphics::PrintText(text.c_str(), textCursorX, textCursorY);
                textCursorX += static_cast<int64_t>(text.size()) * CellWidth;
            }
            if (newline && !Graphics::IsTextMode()) {
                textCursorX = 0;
                textCursorY += CellHeight;
            }
            Graphics::Present();
            return;
        }
        std::cout << text;
        AdvanceTextCursor(text, textCursorCol);
        if (newline) {
            std::cout << std::endl;
            textCursorCol = 0;
        }
    }

    void Console::Print(int64_t i, bool newline) {
        Print(DString(FormatPrintInt(i)), newline);
    }

    void Console::Print(uint64_t i, bool newline) {
        Print(DString(FormatPrintUInt(i)), newline);
    }

    void Console::Print(long double f, bool newline) {
        Print(DString(FormatPrintFloat(f)), newline);
    }

    void Console::Print(bool b, bool newline) {
        Print(b ? static_cast<int64_t>(-1) : static_cast<int64_t>(0), newline);
    }

    void Console::PrintNewline() {
        if (Error::IsPending()) {
            return;
        }
        if (IsConsoleOnly() || (IsTerminal() && (!Graphics::IsActive() || Graphics::GetDest() < 0))) {
            TerminalWrite("\n");
            textCursorCol = 0;
            TerminalFlush();
            return;
        }
        if (Graphics::IsActive() && Graphics::GetDest() >= 0) {
            if (Graphics::IsTextMode()) {
                Graphics::PrintString("", true);
            } else {
                textCursorX = 0;
                textCursorY += CellHeight;
            }
            Graphics::Present();
            return;
        }
        std::cout << std::endl;
        textCursorCol = 0;
    }

} // namespace QBC
