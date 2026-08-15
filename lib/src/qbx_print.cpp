#include "qbx_console.hpp"
#include "qbx_error.hpp"
#include "qbx_graphics.hpp"

#include <cstdio>
#include <iostream>
#include <string>

namespace QBX {

    namespace {

        void AdvanceTextCursor(const std::string &text, int64_t &cursorCol) {
            for (char ch : text) {
                if (ch == '\n') {
                    cursorCol = 0;
                } else if (ch != '\r') {
                    ++cursorCol;
                }
            }
        }

        std::string FilterControlCharacters(const std::string &text) {
            std::string filtered;
            filtered.reserve(text.size());
            for (unsigned char ch : text) {
                if (ch < 0x20) {
                    filtered.push_back(' ');
                } else {
                    filtered.push_back(static_cast<char>(ch));
                }
            }
            return filtered;
        }

    } // namespace

    void Console::Print(std::string_view s, bool newline) {
        if (Error::IsPending()) {
            return;
        }
        const std::string text(s);
        const std::string &output = Console::ControlChrOff() ? FilterControlCharacters(text) : text;
        if (ShouldUseTerminal()) {
            TerminalWrite(output);
            AdvanceTextCursor(output, textCursorCol);
            if (newline) {
                TerminalWrite("\n");
                textCursorCol = 0;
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
        AdvanceTextCursor(output, textCursorCol);
        if (newline) {
            std::cout << std::endl;
            textCursorCol = 0;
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
        if (ShouldUseTerminal()) {
            TerminalWrite("\n");
            textCursorCol = 0;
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
    }

} // namespace QBX
