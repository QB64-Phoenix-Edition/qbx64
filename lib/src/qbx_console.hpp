#pragma once

#include "qbx_core.hpp"
#include "qbx_string.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>

namespace QBC {

    class Console {
      public:
        static void Print(std::string_view s, bool newline = true);
        static void Print(int64_t i, bool newline = true);
        static void Print(uint64_t i, bool newline = true);
        static void Print(long double f, bool newline = true);
        static void Print(bool b, bool newline = true);

        static void Echo(std::string_view s, bool newline = true);
        static void Echo(int64_t i, bool newline = true);
        static void Echo(uint64_t i, bool newline = true);
        static void Echo(long double f, bool newline = true);
        static void Echo(bool b, bool newline = true);

        // Explicit overloads to avoid ambiguity for all numeric types the codegen emits.
        inline static void Print(int8_t v, bool newline = true) {
            Print(static_cast<int64_t>(v), newline);
        }

        inline static void Print(int16_t v, bool newline = true) {
            Print(static_cast<int64_t>(v), newline);
        }

        inline static void Print(int32_t v, bool newline = true) {
            Print(static_cast<int64_t>(v), newline);
        }

        inline static void Print(uint8_t v, bool newline = true) {
            Print(static_cast<uint64_t>(v), newline);
        }

        inline static void Print(uint16_t v, bool newline = true) {
            Print(static_cast<uint64_t>(v), newline);
        }

        inline static void Print(uint32_t v, bool newline = true) {
            Print(static_cast<uint64_t>(v), newline);
        }

        inline static void Print(float v, bool newline = true) {
            std::ostringstream ss;
            ss << std::uppercase << std::setprecision(7) << static_cast<double>(v);
            std::string text = ss.str();
            if (text.find('.') != std::string::npos && text.find('E') == std::string::npos) {
                while (!text.empty() && text.back() == '0') {
                    text.pop_back();
                }
                if (!text.empty() && text.back() == '.') {
                    text.pop_back();
                }
            }
            if (text.rfind("0.", 0) == 0) {
                text.erase(0, 1);
            } else if (text.rfind("-0.", 0) == 0) {
                text.erase(1, 1);
            }
            if (v >= 0.0f) {
                text.insert(text.begin(), ' ');
            }
            text.push_back(' ');
            Print(DString(text), newline);
        }

        inline static void Print(double v, bool newline = true) {
            std::string text = DString::Str(v).Data();
            for (char &ch : text) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            text.push_back(' ');
            Print(DString(text), newline);
        }

        inline static void Echo(int8_t v, bool newline = true) {
            Echo(static_cast<int64_t>(v), newline);
        }

        inline static void Echo(int16_t v, bool newline = true) {
            Echo(static_cast<int64_t>(v), newline);
        }

        inline static void Echo(int32_t v, bool newline = true) {
            Echo(static_cast<int64_t>(v), newline);
        }

        inline static void Echo(uint8_t v, bool newline = true) {
            Echo(static_cast<uint64_t>(v), newline);
        }

        inline static void Echo(uint16_t v, bool newline = true) {
            Echo(static_cast<uint64_t>(v), newline);
        }

        inline static void Echo(uint32_t v, bool newline = true) {
            Echo(static_cast<uint64_t>(v), newline);
        }

        inline static void Echo(float v, bool newline = true) {
            std::ostringstream ss;
            ss << std::uppercase << std::setprecision(7) << static_cast<double>(v);
            std::string text = ss.str();
            if (text.find('.') != std::string::npos && text.find('E') == std::string::npos) {
                while (!text.empty() && text.back() == '0') {
                    text.pop_back();
                }
                if (!text.empty() && text.back() == '.') {
                    text.pop_back();
                }
            }
            if (text.rfind("0.", 0) == 0) {
                text.erase(0, 1);
            } else if (text.rfind("-0.", 0) == 0) {
                text.erase(1, 1);
            }
            if (v >= 0.0f) {
                text.insert(text.begin(), ' ');
            }
            text.push_back(' ');
            Echo(DString(text), newline);
        }

        inline static void Echo(double v, bool newline = true) {
            std::string text = DString::Str(v).Data();
            for (char &ch : text) {
                if (ch == 'E' || ch == 'e') {
                    ch = 'D';
                }
            }
            text.push_back(' ');
            Echo(DString(text), newline);
        }

        static void PrintNewline();
        static void PrintTab(int32_t column = -1);
        static void PrintSpc(int32_t count);
        static void Locate(int32_t row, int32_t col, QBBool visible = QBTrue);
        static void Cls();
        static int32_t Width();
        static int32_t Height();
        static void Input(int32_t count, int32_t newline);
        static DString InputLine();
        static DString InputString(int32_t count, int32_t fileNum);
        static int32_t inputVariableTypes[256];
        static void *inputVariableOffsets[256];

      private:
        static constexpr int32_t CellWidth = 8;
        static constexpr int32_t CellHeight = 16;

        static int32_t textCursorX;
        static int32_t textCursorY;
        static int32_t textCursorCol;
    };

} // namespace QBC
