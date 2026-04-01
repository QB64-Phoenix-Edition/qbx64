#include "qbx_console.hpp"
#include <cstdio>
#include <iomanip>

namespace qbx64 {

int32_t Console::input_variabletypes[256];
void* Console::input_variableoffsets[256];

void Console::Print(const String& s, bool newline) {
    std::cout << s.Data();
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::Print(int64_t i, bool newline) {
    std::cout << i << " ";
    if (newline) {
        std::cout << std::endl;
    }
}

void Console::Print(long double f, bool newline) {
    std::cout << f << " ";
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

void Console::PrintTab(int32_t column) {
    if (column < 0) {
        std::cout << "\t";
    } else {
        std::cout << " "; 
    }
}

void Console::PrintSpc(int32_t count) {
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
}

int32_t Console::Width() {
    return 80;
}

int32_t Console::Height() {
    return 25;
}

void Console::Input(int32_t count, int32_t newline) {
    (void)count; (void)newline;
    // TODO: Implement input
}

} // namespace qbx64
