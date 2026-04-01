#pragma once

#include "qbx_string.hpp"
#include <iostream>
#include <variant>

namespace qbx64 {

class Console {
public:
    // Basic print functions using overloading for different types
    static void Print(const String& s, bool newline = true);
    static void Print(int64_t i, bool newline = true);
    static void Print(long double f, bool newline = true);
    static void Print(bool b, bool newline = true);

    // Handle empty PRINT (just a newline)
    static void PrintNewline();

    // Placeholder for TAB and SPC
    static void PrintTab(int32_t column = -1);
    static void PrintSpc(int32_t count);

    // Console control
    static void Locate(int32_t row, int32_t col, bool visible = true);
    static void Cls();
    
    // Screen information
    static int32_t Width();
    static int32_t Height();

    // Modern input stub
    static void Input(int32_t count, int32_t newline);
    static int32_t input_variabletypes[256];
    static void* input_variableoffsets[256];
};

} // namespace qbx64
