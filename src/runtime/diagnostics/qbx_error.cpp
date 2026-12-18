// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "qbx_error.hpp"
#include "console/qbx_console.hpp"
#include <cstdio>
#include <cstdlib>

namespace QBX {

    [[noreturn]] void Error::AbortUnhandled() {
        const auto code = Error::GetCode();
        const auto message = Error::Message(code);
        std::fprintf(stderr, "Runtime: unhandled BASIC error %d (%s)\n  file: %s\n  line: %d\n", static_cast<int32_t>(code), message.Data(),
                     Error::GetIncludedErrorFile().Length() > 0 ? Error::GetIncludedErrorFile().Data() : Error::GetErrorFile().Data(), Error::GetErrorLine());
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
