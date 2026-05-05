#include "qbx_console.hpp"
#include "qbx_graphics.hpp"
#include "qbx_legacy.hpp"
#include <cstdio>
#include <iomanip>

namespace QBC {

    namespace {
        constexpr int32_t ConsoleCellWidth = 8;
        constexpr int32_t ConsoleCellHeight = 16;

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

        std::string FormatPrintBool(bool b) {
            return b ? "-1 " : " 0 ";
        }
    } // namespace

    // --- Console ---

    int32_t Console::inputVariableTypes[256];
    void *Console::inputVariableOffsets[256];
    int32_t Console::textCursorX = 0;
    int32_t Console::textCursorY = 0;
    int32_t Console::textCursorCol = 0;

    static void AdvanceTextCursor(const std::string &text, int32_t &cursorCol) {
        for (char ch : text) {
            if (ch == '\n') {
                cursorCol = 0;
            } else if (ch != '\r') {
                ++cursorCol;
            }
        }
    }

    void Console::Print(std::string_view s, bool newline) {
        const std::string text(s);
        if (Graphics::IsActive()) {
            Graphics::PrintText(text.c_str(), textCursorX, textCursorY);
            textCursorX += static_cast<int32_t>(text.size()) * ConsoleCellWidth;
            if (newline) {
                textCursorX = 0;
                textCursorY += ConsoleCellHeight;
                Graphics::Present();
            }
        } else {
            std::cout << text;
            AdvanceTextCursor(text, textCursorCol);
            if (newline) {
                std::cout << std::endl;
                textCursorCol = 0;
            }
        }
        if (newline) {
            if (Graphics::IsActive()) {
                return;
            }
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
        Print(DString(FormatPrintBool(b)), newline);
    }

    void Console::Echo(std::string_view s, bool newline) {
        std::fwrite(s.data(), 1, s.size(), stderr);
        if (newline) {
            std::fputc('\n', stderr);
        }
        if (Graphics::IsActive()) {
            Console::Print(s, newline);
        }
    }

    void Console::Echo(int64_t i, bool newline) {
        Echo(DString(FormatPrintInt(i)), newline);
    }

    void Console::Echo(uint64_t i, bool newline) {
        Echo(DString(FormatPrintUInt(i)), newline);
    }

    void Console::Echo(long double f, bool newline) {
        Echo(DString(FormatPrintFloat(f)), newline);
    }

    void Console::Echo(bool b, bool newline) {
        Echo(DString(FormatPrintBool(b)), newline);
    }

    void Console::PrintNewline() {
        if (Graphics::IsActive()) {
            textCursorX = 0;
            textCursorY += ConsoleCellHeight;
            Graphics::Present();
            return;
        }
        std::cout << std::endl;
        textCursorCol = 0;
    }

    void Console::PrintTab(int32_t column) {
        constexpr int32_t ColumnWidth = 14;
        if (Graphics::IsActive()) {
            int32_t currentCol = textCursorX / ConsoleCellWidth;
            int32_t xsize = Width();
            int32_t targetCol = 0;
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
                    textCursorY += ConsoleCellHeight;
                    targetCol = 0;
                }
            }
            textCursorX = targetCol * ConsoleCellWidth;
            return;
        }

        int32_t currentCol = textCursorCol;
        int32_t xsize = Width();
        int32_t targetCol = 0;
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
                currentCol = 0;
                targetCol = 0;
            }
        }

        if (targetCol > currentCol) {
            const int32_t spaces = targetCol - currentCol;
            std::string pad(static_cast<size_t>(spaces), ' ');
            std::cout << pad;
            textCursorCol += spaces;
        }
    }

    void Console::PrintSpc(int32_t count) {
        if (count < 0) {
            count = 0;
        }
        const int32_t xsize = Width();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<size_t>(count), ' ');
            Print(DString(pad), false);
        }
    }

    void Console::Locate(int32_t row, int32_t col, bool visible) {
        (void)row;
        (void)col;
        (void)visible;
    }

    void Console::Cls() {
        if (Graphics::IsActive()) {
            Graphics::Cls();
            textCursorX = 0;
            textCursorY = 0;
        }
    }

    int32_t Console::Width() {
        return Graphics::IsActive() ? Graphics::GetWidth() / ConsoleCellWidth : 80;
    }

    int32_t Console::Height() {
        return Graphics::IsActive() ? Graphics::GetHeight() / ConsoleCellHeight : 25;
    }

    void Console::Input(int32_t count, int32_t newline) {
        (void)count;
        (void)newline;
    }

    // --- PRINT USING Helpers ---

    // Helper to format a value into a PRINT USING formatted string
    static DString FormatPrintUsing(std::string_view format, int32_t &pos, std::string_view valueStr) {
        DString result;
        const char *fmt = format.data();
        const char *val = valueStr.data();
        size_t valIdx = 0;
        size_t valLen = valueStr.size();

        while (fmt[pos] != '\0') {
            if (fmt[pos] == '#') {
                // Numeric field: consume a full run of # and right-align the numeric text.
                int32_t width = 0;
                while (fmt[pos + width] == '#') {
                    width++;
                }

                std::string numeric(val, valLen);
                size_t first = numeric.find_first_not_of(' ');
                size_t last = numeric.find_last_not_of(' ');
                if (first == std::string::npos) {
                    numeric.clear();
                } else {
                    numeric = numeric.substr(first, last - first + 1);
                }

                if ((int32_t)numeric.size() > width) {
                    numeric = numeric.substr(numeric.size() - (size_t)width);
                }

                int32_t pad = width - (int32_t)numeric.size();
                for (int32_t i = 0; i < pad; ++i) {
                    result = result + DString(" ", 1);
                }
                if (!numeric.empty()) {
                    result = result + DString(numeric);
                }
                pos += width;
            } else if (fmt[pos] == '&') {
                // DString field - insert entire string
                result = result + DString(val + valIdx, valLen - valIdx);
                valIdx = valLen;
                pos++;
            } else if (fmt[pos] == '!') {
                // Single character field
                if (valIdx < valLen) {
                    result = result + DString(&val[valIdx], 1);
                    valIdx++;
                } else {
                    result = result + DString(" ", 1);
                }
                pos++;
            } else if (fmt[pos] == ',') {
                // Field separator - return for next field
                pos++;
                break;
            } else if (fmt[pos] == ';') {
                // Suppress newline - skip
                pos++;
            } else if (fmt[pos] == '_') {
                // Escape sequence - next character is literal
                pos++;
                if (fmt[pos] != '\0') {
                    result = result + DString(&fmt[pos], 1);
                    pos++;
                }
            } else if (fmt[pos] == '\n' || fmt[pos] == '\r') {
                // Newline in format
                result = result + DString(&fmt[pos], 1);
                pos++;
                break;
            } else {
                // Literal character
                result = result + DString(&fmt[pos], 1);
                pos++;
            }
        }

        return result;
    }

    int32_t print_using(std::string_view format, int32_t pos, DString &text, std::string_view value) {
        DString formatted = FormatPrintUsing(format, pos, value);
        text = text + formatted;
        return pos;
    }

    int32_t print_using_single(std::string_view format, float value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_double(std::string_view format, double value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(value);
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_float(std::string_view format, long double value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_integer64(std::string_view format, int64_t value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    int32_t print_using_uinteger64(std::string_view format, uint64_t value, int32_t pos, DString &text) {
        DString valueStr = DString::Str(static_cast<double>(value));
        return print_using(format, pos, text, valueStr);
    }

    // SPC function wrapper - returns a string of spaces
    DString func_spc(int32_t count) {
        if (count <= 0)
            return DString();
        return DString(std::string((size_t)count, ' '));
    }

} // namespace QBC
