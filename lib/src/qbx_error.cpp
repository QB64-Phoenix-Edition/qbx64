#include "qbx_error.hpp"
#include "../raylib/include/raylib.h"
#include <cstdlib>

namespace QBC {

    // Global reference variables for backward compatibility with generated code.
    // Generated code accesses error state via QBC::var_int32_error_* as variables.
    int32_t &var_int32_error_goto_line = Error::Instance().GotoLine();       // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    int32_t &var_int32_error_handling = Error::Instance().HandlingFlag();    // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    int32_t &var_int32_error_err = Error::Instance().ErrorErr();             // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    int32_t &var_int32_error_retry = Error::Instance().RetryFlag();          // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)
    std::stack<int32_t> &var_stack_error_handler_history = Error::Instance().HandlerHistory(); // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

    [[noreturn]] void abort_unhandled_error() {
        int32_t code = Error::Instance().GetCode();
        const char *message = Error::GetMessage(static_cast<Error::Code>(code));
        TraceLog(LOG_ERROR, "Runtime: unhandled BASIC error %d (%s) at line %d", code, message, Error::Instance().GetErrorLine());
        std::exit(99);
    }

} // namespace QBC
