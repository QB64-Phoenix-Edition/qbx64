#pragma once

#include <cstdint>

namespace QBX {
    namespace Shell {

        /// Execute a shell command. If wait is true the call blocks until the
        /// child exits and the returned value is the process exit code. If wait is
        /// false the child is launched asynchronously and 0 is returned on success.
        /// hideWindow requests a hidden console on Windows (no-op on POSIX).
        int32_t Run(const char *command, bool hideWindow, bool wait);

        /// Open an interactive shell. If wait is true the call blocks until the
        /// shell is closed. hideWindow requests a hidden console on Windows.
        int32_t Open(bool hideWindow = false, bool wait = true);

    } // namespace Shell
} // namespace QBX
