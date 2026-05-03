#include "qbx_error.hpp"
#include "../raylib/include/raylib.h"
#include <cstdlib>

namespace QBC {

    int32_t var_int32_new_error = 0;
    int32_t var_int32_error_occurred = 0;
    int32_t var_int32_error_goto_line = 0;
    int32_t var_int32_error_handling = 0;
    int32_t var_int32_error_err = 0;
    int32_t var_int32_error_retry = 0;
    int32_t var_int32_error_line = 0;
    int32_t var_int32_error_incl_line = 0;
    String var_string_error_file = String();
    String var_string_error_incl_file = String();
    std::stack<int32_t> var_stack_error_handler_history;

    [[noreturn]] void abort_unhandled_error() {
        int32_t code = CurrentErrorCode();
        TraceLog(LOG_ERROR, "Runtime: unhandled BASIC error %d (%s) at line %d", code, GetErrorMessage(static_cast<ErrorCode>(static_cast<uint16_t>(code))),
                 var_int32_error_line);
        std::exit(99);
    }

} // namespace QBC
