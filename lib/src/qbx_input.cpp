#include "qbx_console.hpp"

#include <iostream>
#include <string>

namespace QBX {

    void Console::Input(int64_t count, int64_t newline) {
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

    DString Console::InputString(int64_t count, int64_t fileNum) {
        (void)fileNum;
        if (count <= 0) {
            return DString("");
        }
        return DString(std::string(static_cast<std::size_t>(count), ' '));
    }

} // namespace QBX
