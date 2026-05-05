#include "qbx_error.hpp"
#include "../raylib/include/raylib.h"
#include <cstdlib>

namespace QBC {

    [[noreturn]] void Error_AbortUnhandled() {
        const auto code = Error_GetCode();
        const auto message = Error_GetMessage(code);
        TraceLog(LOG_ERROR, "Runtime: unhandled BASIC error %d (%s) at line %d", code, message.Data(), Error_GetErrorLine());
        std::exit(99);
    }

} // namespace QBC
