#include "qbx_error.hpp"
#include "../external/raylib/include/raylib.h"
#include <cstdlib>

namespace QBX {

    [[noreturn]] void Error::AbortUnhandled() {
        const auto code = Error::GetCode();
        const auto message = Error::Message(code);
        TraceLog(LOG_ERROR, "Runtime: unhandled BASIC error %d (%s) at line %d", static_cast<int32_t>(code), message.Data(), Error::GetErrorLine());
        std::exit(99);
    }

} // namespace QBX
