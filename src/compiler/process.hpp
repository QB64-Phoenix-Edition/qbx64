// QBX64 Compiler
// Copyright (c) 2026, QB64 Phoenix Edition Team

#pragma once

#include "../runtime/system/qbx_process.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace QBC {
    namespace Process {

        /// Invoke an external program by argv. Inherits stdio, waits, and
        /// returns the child's exit code (or -1 if the process could not start).
        /// Internally uses `QBX::Process::Run` (`posix_spawnp`/`waitpid` on
        /// POSIX, `CreateProcessA` on Windows).
        inline int32_t Run(const std::vector<std::string> &command, std::string *errText = nullptr) {
            return QBX::Process::Run(command, errText, false);
        }

    } // namespace Process
} // namespace QBC
