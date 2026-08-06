#include "qbx_console.hpp"

#include <iostream>
#include <string>

namespace QBC {

    void Console::Input(int32_t count, int32_t newline) {
        (void)count;
        (void)newline;
    }

    DString Console::InputLine() {
        if (IsTerminalInput()) {
            DString line = ReadLine();
            textCursorCol = 0;
            return line;
        }
        std::string line;
        std::getline(std::cin, line);
        return DString(line);
    }

    DString Console::InputString(int32_t count, int32_t fileNum) {
        (void)fileNum;
        if (count <= 0) {
            return DString("");
        }
        return DString(std::string(static_cast<std::size_t>(count), ' '));
    }

} // namespace QBC
