#include "qbx_console.hpp"
#include <cstdio>
#include <iomanip>

namespace qbx64 {

void Console::Print(const String& s, bool newline) {
    std::cout << s.Data();
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::Print(qbs* s, bool newline) {
    if (s && s->len > 0) {
        std::cout.write(reinterpret_cast<const char*>(s->chr), s->len);
    }
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::Print(Int64 i, bool newline) {
    std::cout << i << " ";
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::Print(Float128 f, bool newline) {
    std::cout << static_cast<long double>(f) << " ";
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::Print(bool b, bool newline) {
    std::cout << (b ? "-1 " : "0 ");
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::PrintNewline() {
    std::cout << std::endl;
}

void Console::PrintTab(Int32 column) {
    // Basic implementation for now
    if (column < 0) {
        // Handle comma-separated PRINT (tab zones)
        std::cout << "\t";
    } else {
        // Handle TAB(n)
        // TODO: Implement actual terminal tab positioning
        std::cout << " "; 
    }
}

void Console::PrintSpc(Int32 count) {
    if (count > 0) {
        std::cout << std::string(count, ' ');
    }
}

void Console::Locate(int32_t row, int32_t col, bool visible) {
    (void)row; (void)col; (void)visible;
    TraceLog(LOG_INFO, "Console::Locate(%d, %d, %d)", row, col, visible);
}

void Console::Cls() {
    TraceLog(LOG_INFO, "Console::Cls()");
    // TODO: Implement actual screen clearing using Raylib or ANSI escapes
}


Int32 Console::Width() {
    return 80; // Placeholder
}

Int32 Console::Height() {
    return 25; // Placeholder
}

} // namespace qbx64
