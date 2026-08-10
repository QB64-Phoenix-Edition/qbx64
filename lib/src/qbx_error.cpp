#include "qbx_error.hpp"
#include "../external/raylib/include/raylib.h"
#include "qbx_console.hpp"
#include <cstdlib>

namespace QBX {

    [[noreturn]] void Error::AbortUnhandled() {
        const auto code = Error::GetCode();
        const auto message = Error::Message(code);
        TraceLog(LOG_ERROR, "Runtime: unhandled BASIC error %d (%s) at line %d", static_cast<int32_t>(code), message.Data(), Error::GetErrorLine());
        std::exit(99);
    }

    void Error::Assert(bool condition, const DString &message, bool console, int32_t sourceLine, const char *includedFile, const char *mainFile) {
        if (condition) {
            return;
        }
        SetLineInfo(sourceLine, includedFile, mainFile);
        if (console && message.Length() > 0) {
            Console::Print(message, true);
        }
        Raise(console ? Code::AssertFailedCheckConsoleForDescription : Code::AssertFailed);
    }

} // namespace QBX
