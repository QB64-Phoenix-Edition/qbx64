// QBX64 Runtime
// Copyright (c) 2026, QB64 Phoenix Edition Team

#include "../qbx_shell.hpp"

#include "../qbx_process.hpp"

namespace QBX {
    namespace Shell {

        int32_t Run(const char *command, bool hideWindow, bool wait) {
            if (!command) {
                return -1;
            }
            int32_t exitCode = 0;
            if (QBX::Process::RunShellCommand(command, hideWindow, wait, &exitCode, nullptr) != 0) {
                return -1;
            }
            return exitCode;
        }

        int32_t Open(bool hideWindow, bool wait) {
            return QBX::Process::OpenShell(hideWindow, wait, nullptr);
        }

    } // namespace Shell
} // namespace QBX
