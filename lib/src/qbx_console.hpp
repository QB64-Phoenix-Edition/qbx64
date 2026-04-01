#pragma once

#include "qbx_string.hpp"
#include <iostream>

namespace qbx64 {

class Console {
public:
    static void Print(const String& s, bool newline = true);
    static void Print(int64_t i, bool newline = true);
    static void Print(long double f, bool newline = true);
    static void Print(bool b, bool newline = true);
    static void PrintNewline();
    static void PrintTab(int32_t column = -1);
    static void PrintSpc(int32_t count);
    static void Locate(int32_t row, int32_t col, bool visible = true);
    static void Cls();
    static int32_t Width();
    static int32_t Height();
    static void Input(int32_t count, int32_t newline);
    static int32_t inputVariableTypes[256];
    static void* inputVariableOffsets[256];
};

} // namespace qbx64
