#pragma once

#include "qbx_string.hpp"
#include <iostream>
#include <variant>

namespace qbx64 {

class Console {
public:
    // Basic print functions using overloading for different types
    static void Print(const String& s, bool newline = true);
    static void Print(qbs* s, bool newline = true);
    static void Print(Int64 i, bool newline = true);
    static void Print(Float128 f, bool newline = true);
    static void Print(bool b, bool newline = true);

    // Handle empty PRINT (just a newline)
    static void PrintNewline();

    // Placeholder for TAB and SPC
    static void PrintTab(Int32 column = -1);
    static void PrintSpc(Int32 count);

    // Console control
    static void Locate(Int32 row, Int32 col, bool visible = true);
    static void Cls();
    
    // Screen information
    static Int32 Width();
    static Int32 Height();
};

} // namespace qbx64
