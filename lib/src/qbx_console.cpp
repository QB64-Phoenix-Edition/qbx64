#include "qbx_console.hpp"

namespace QBC {

    int32_t Console::inputVariableTypes[256] = {};
    void *Console::inputVariableOffsets[256] = {};
    int32_t Console::textCursorX = 0;
    int32_t Console::textCursorY = 0;
    int32_t Console::textCursorCol = 0;

} // namespace QBC
