#include "qbx_console.hpp"

#include <string>

namespace QBC {

    int32_t Console::inputVariableTypes[256] = {};
    void *Console::inputVariableOffsets[256] = {};
    int32_t Console::textCursorX = 0;
    int32_t Console::textCursorY = 0;
    int32_t Console::textCursorCol = 0;

    void Console::PrintSpc(int32_t count) {
        if (count < 0) {
            count = 0;
        }
        const int32_t xsize = Width();
        if (xsize > 0) {
            count %= xsize;
        }
        if (count > 0) {
            std::string pad(static_cast<std::size_t>(count), ' ');
            Print(DString(pad), false);
        }
    }

} // namespace QBC
