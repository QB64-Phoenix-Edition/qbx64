#include "qbx_error.hpp"
#include "../raylib/include/raylib.h"
#include <cstdlib>

namespace QBC {

    [[noreturn]] void AbortUnhandledError() {
        int32_t code = static_cast<int32_t>(Error::Instance().GetCode());
        const char *message = Error::GetMessage(static_cast<Error::Code>(code));
        TraceLog(LOG_ERROR, "Runtime: unhandled BASIC error %d (%s) at line %d", code, message, Error::Instance().GetErrorLine());
        std::exit(99);
    }

} // namespace QBC
