#include "qbx_console.hpp"

#include <iostream>
#include <string>

namespace QBC {

    void Console::Input(int32_t count, int32_t newline) {
        (void)count;
        (void)newline;
    }

    DString Console::InputLine() {
        std::string line;
        std::getline(std::cin, line);
        return DString(line);
    }

} // namespace QBC
